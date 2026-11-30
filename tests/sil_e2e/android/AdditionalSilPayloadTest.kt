package com.vdcs.mobile.data

import com.vdcs.mobile.data.protocol.MessageCodec
import com.vdcs.mobile.data.protocol.VehicleMessage
import com.vdcs.mobile.domain.logic.FreshnessEvaluator
import com.vdcs.mobile.domain.logic.RequestTracker
import com.vdcs.mobile.domain.logic.WarningHistory
import com.vdcs.mobile.domain.model.Quality
import com.vdcs.mobile.domain.model.WarningRecord
import java.io.File
import org.junit.Assert.*
import org.junit.Test

/** Consumes only bytes emitted by the linked ESP32 Gateway. No DemoTransport,
 * test payload builder, encoder clone or replacement state mapper is used. */
class AdditionalSilPayloadTest {
    @Test fun consumeActualEsp32Payloads() {
        val dir = File(requireNotNull(System.getProperty("sil.artifacts")))
        val report = StringBuilder()
        var total = 0
        var envCount = 0
        var occupantCount = 0
        var sourceStaleSeen = false
        val cases = listOf("normal", "caution", "emergency", "downgrade", "clear",
            "no_object", "invalid", "no_echo", "recover", "restored", "initial_no_data")
        for (case in cases) {
            val storage = object : WarningHistoryStorage {
                override fun load(): List<WarningRecord> = emptyList()
                override fun save(records: List<WarningRecord>) = Unit
            }
            val config = VdcsConfig()
            val store = VehicleStateStore(
                RequestTracker(config.resultDeadlines(), config.recentRequestLimit),
                DisplayProjector(FreshnessEvaluator(), config.fastStaleMs, config.slowStaleMs),
                WarningHistory(config.warningHistoryLimit), storage)
            assertNull(store.vehicle.value.environment)
            assertNull(store.vehicle.value.occupant)
            var at = 0L
            var count = 0
            var rearExpected = false
            var session: Long? = null
            File(dir, "${case}_ble.txt").forEachLine { line ->
                val fields = line.trim().split(' ')
                assertEquals(7, fields.size)
                at = fields[1].toLong()
                val type = fields[2].toInt(16)
                val payload = fields[6].chunked(2).map { it.toInt(16).toByte() }.toByteArray()
                val message = MessageCodec().decode(type, payload)
                assertNotNull("$case: product decoder rejected ESP32 bytes", message)
                val m = message!!
                val context = m.context!!
                assertEquals(0x11223344L, context.deviceContextId)
                assertEquals(0x12345678L, context.domainBootId)
                assertEquals(0L, context.queryId)
                if (session == null) session = context.sessionId
                assertEquals(session, context.sessionId)
                store.apply(m, at)
                store.publish(at)
                when (m) {
                    is VehicleMessage.CisEnvironment -> {
                        envCount++
                        if (m.temperature.valid) assertEquals(2350L, m.temperature.raw)
                        if (m.humidity.valid) assertEquals(5500L, m.humidity.raw)
                        if (m.illuminance.valid) assertEquals(300L, m.illuminance.raw)
                        val env = store.vehicle.value.environment!!
                        if (m.temperature.valid) assertEquals(23.5, env.temperatureC.value!!, .001)
                        if (m.humidity.valid) assertEquals(55.0, env.humidityPercent.value!!, .001)
                        if (env.temperatureC.quality == Quality.STALE) sourceStaleSeen = true
                    }
                    is VehicleMessage.CisOccupant -> {
                        occupantCount++
                        val occ = store.vehicle.value.occupant!!
                        if (m.presenceValid) assertEquals(m.presence == 1, occ.present.value)
                        if (m.countValid) assertEquals(m.count, occ.count.value)
                        if (case == "no_object") { assertEquals(false, occ.present.value); assertEquals(0, occ.count.value) }
                    }
                    is VehicleMessage.CisRear -> {
                        val rear = store.vehicle.value.rear!!
                        val expected = when(case) {
                            "normal", "clear" -> 1000
                            "caution", "downgrade", "recover", "restored" -> 600
                            "emergency" -> 300
                            else -> null
                        }
                        if (expected != null && m.valid && m.distanceRaw == expected) rearExpected = true
                        if (case == "no_object") { assertEquals(1, m.proximityStatus); assertNull(rear.distanceCm.value); rearExpected = true }
                        if (case == "invalid") { assertFalse(m.valid); assertEquals(Quality.INVALID, rear.distanceCm.quality); rearExpected = true }
                        if (case == "no_echo") { assertFalse(m.valid); assertNotEquals(Quality.OK, rear.distanceCm.quality); rearExpected = true }
                    }
                    else -> fail("Unexpected type $type: no synthetic data or enabled query allowed")
                }
                report.append("$case at=$at type=${type.toString(16)} state=${store.vehicle.value}\n")
                count++
            }
            if (case == "initial_no_data") {
                assertEquals(0, count)
                assertNull(store.vehicle.value.rear)
            } else { assertTrue("$case missing expected rear state", rearExpected) }
            // Same actual source snapshot ages on the Android clock. Silence
            // does not become a new sensor observation or a fresh value.
            store.publish(at + 1001)
            store.vehicle.value.rear?.let { assertNotEquals(Quality.OK, it.distanceCm.quality) }
            store.vehicle.value.environment?.let { assertNotEquals(Quality.OK, it.temperatureC.quality) }
            report.append("$case PASS payloads=$count; after_silence=${store.vehicle.value}\n")
            total += count
        }
        assertTrue(envCount > 0)
        assertTrue(occupantCount > 0)
        assertTrue("actual CIS SOURCE_AGE was not projected stale", sourceStaleSeen)
        assertEquals("VSS default status TTL remains unapproved: no fabricated payload", "", File(dir, "vss_ble.txt").readText())
        report.append("STAGED Android payload consumption PASS: payloads=$total environment=$envCount occupant=$occupantCount; VSS default path BLOCKED\n")
        File(dir, "android_projection.log").writeText(report.toString())
        println(report.lines().filter { it.contains("PASS") }.joinToString("\n"))
    }
}
