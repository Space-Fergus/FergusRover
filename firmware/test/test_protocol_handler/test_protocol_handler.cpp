#include <Arduino.h>
#include <cstring>
#include <unity.h>

#include "communication/protocol/protocol_handler.h"
#include "communication/protocol/protocol_serializer.h"

Protocol::ProtocolHandler handler(false); // Never touches physical motor outputs.
Protocol::ProtocolSerializer serializer;

void setUp() {
    handler.begin();
}

void tearDown() {}

void test_drive_is_accepted_without_ack() {
    const String json =
        "{\"v\":1,\"type\":\"drive\",\"seq_num\":1,"
        "\"motors\":[0,0,0,0,0,0]}";

    const Protocol::HandlerResult result = handler.handle(json);

    TEST_ASSERT_TRUE(result.parsed);
    TEST_ASSERT_TRUE(result.valid);
    TEST_ASSERT_TRUE(result.commandReady);
    TEST_ASSERT_FALSE(result.ackRequired);
    TEST_ASSERT_FALSE(result.ackReady);
}

void test_stop_returns_accepted_ack() {
    const Protocol::HandlerResult result = handler.handle(
        "{\"v\":1,\"type\":\"stop\",\"seq_num\":1}"
    );

    TEST_ASSERT_TRUE(result.commandReady);
    TEST_ASSERT_TRUE(result.ackRequired);
    TEST_ASSERT_TRUE(result.ackReady);
    TEST_ASSERT_EQUAL(Protocol::AckStatus::Accepted, result.ack.status);
}

void test_clear_fault_outside_fault_state_is_rejected_with_ack() {
    const Protocol::HandlerResult result = handler.handle(
        "{\"v\":1,\"type\":\"clear_fault\",\"seq_num\":1}"
    );

    TEST_ASSERT_FALSE(result.commandReady);
    TEST_ASSERT_TRUE(result.ackReady);
    TEST_ASSERT_EQUAL(Protocol::AckStatus::Rejected, result.ack.status);
    TEST_ASSERT_EQUAL(Protocol::RejectionReason::InvalidState, result.ack.reason);
}

void test_stale_stop_sequence_is_rejected() {
    const Protocol::HandlerResult first = handler.handle(
        "{\"v\":1,\"type\":\"stop\",\"seq_num\":10}"
    );
    TEST_ASSERT_TRUE(first.commandReady);

    const Protocol::HandlerResult stale = handler.handle(
        "{\"v\":1,\"type\":\"stop\",\"seq_num\":10}"
    );

    TEST_ASSERT_FALSE(stale.valid);
    TEST_ASSERT_FALSE(stale.commandReady);
    TEST_ASSERT_TRUE(stale.ackReady);
    TEST_ASSERT_EQUAL(Protocol::RejectionReason::StaleSequence, stale.ack.reason);
}

void test_old_drive_is_rejected_after_fault_recovery() {
    const Protocol::HandlerResult drive = handler.handle(
        "{\"v\":1,\"type\":\"drive\",\"seq_num\":1,"
        "\"motors\":[10,0,0,0,0,0]}"
    );
    TEST_ASSERT_TRUE(drive.commandReady);

    delay(300);
    handler.update();

    const Protocol::HandlerResult recovery = handler.handle(
        "{\"v\":1,\"type\":\"clear_fault\",\"seq_num\":2}"
    );
    TEST_ASSERT_TRUE(recovery.commandReady);
    TEST_ASSERT_TRUE(recovery.ackReady);
    TEST_ASSERT_EQUAL(Protocol::AckStatus::Accepted, recovery.ack.status);

    const Protocol::HandlerResult bufferedDrive = handler.handle(
        "{\"v\":1,\"type\":\"drive\",\"seq_num\":1,"
        "\"motors\":[10,0,0,0,0,0]}"
    );
    TEST_ASSERT_FALSE(bufferedDrive.valid);
    TEST_ASSERT_FALSE(bufferedDrive.commandReady);
    TEST_ASSERT_EQUAL(Protocol::RejectionReason::StaleSequence, bufferedDrive.rejectionReason);
}

void test_ack_serializer_outputs_protocol_json() {
    Protocol::AckMessage ack{};
    ack.version = 1;
    ack.seqNum = 42;
    ack.status = Protocol::AckStatus::Rejected;
    ack.reason = Protocol::RejectionReason::InvalidState;

    String json;
    TEST_ASSERT_TRUE(serializer.serializeAck(ack, json));
    TEST_ASSERT_NOT_NULL(strstr(json.c_str(), "\"type\":\"ack\""));
    TEST_ASSERT_NOT_NULL(strstr(json.c_str(), "\"seq_num\":42"));
    TEST_ASSERT_NOT_NULL(strstr(json.c_str(), "\"status\":\"rejected\""));
    TEST_ASSERT_NOT_NULL(strstr(json.c_str(), "\"reason\":\"invalid_state\""));
}

void setup() {
    UNITY_BEGIN();
    RUN_TEST(test_drive_is_accepted_without_ack);
    RUN_TEST(test_stop_returns_accepted_ack);
    RUN_TEST(test_clear_fault_outside_fault_state_is_rejected_with_ack);
    RUN_TEST(test_stale_stop_sequence_is_rejected);
    RUN_TEST(test_old_drive_is_rejected_after_fault_recovery);
    RUN_TEST(test_ack_serializer_outputs_protocol_json);
    UNITY_END();
}

void loop() {
    delay(1000);
}
