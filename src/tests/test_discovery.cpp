#include <stdio.h>
#include <string.h>

#include "../discovery/protocol/DeviceProtocol.h"
#include "arduino_stub.h"

static int failures = 0;

static void expect(bool condition, const char* message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    failures++;
  }
}

static void testEncodeAnnounce() {
  uint8_t buffer[ANNOUNCE_PACKET_SIZE];
  expect(encodeAnnouncePacket(buffer, sizeof(buffer), 0x0A0B0C0D, 1, 0x1234),
         "encode announce succeeds");
  const uint8_t expected[] = {0x07, 0x0A, 0x0B, 0x0C, 0x0D, 0x01, 0x12, 0x34};
  expect(memcmp(buffer, expected, sizeof(expected)) == 0,
         "announce bytes are BE id/kind/port");

  expect(!encodeAnnouncePacket(buffer, ANNOUNCE_PACKET_SIZE - 1, 0x0A0B0C0D, 1, 80),
         "encode rejects short buffer");
  expect(!encodeAnnouncePacket(nullptr, ANNOUNCE_PACKET_SIZE, 0x0A0B0C0D, 1, 80),
         "encode rejects null buffer");
  expect(!encodeAnnouncePacket(buffer, sizeof(buffer), 0, 1, 80),
         "encode rejects zero id");
  expect(!encodeAnnouncePacket(buffer, sizeof(buffer), BROADCAST_ADDRESS, 1, 80),
         "encode rejects broadcast id");
  expect(!encodeAnnouncePacket(buffer, sizeof(buffer), 0x0A0B0C0D, 0, 80),
         "encode rejects kind 0");
  expect(!encodeAnnouncePacket(buffer, sizeof(buffer), 0x0A0B0C0D, 3, 80),
         "encode rejects kind 3");
  expect(!encodeAnnouncePacket(buffer, sizeof(buffer), 0x0A0B0C0D, 1, 0),
         "encode rejects zero http port");
  expect(encodeAnnouncePacket(buffer, sizeof(buffer), 0x0A0B0C0D, 2, 65535),
         "encode accepts Android kind and max port");
  expect(buffer[5] == 2 && buffer[6] == 0xFF && buffer[7] == 0xFF,
         "encode writes Android kind and port");
}

static void testSendAnnounce() {
  DeviceProtocol protocol;
  protocol.setup(0x11223344);

  uint8_t sentData[32] = {};
  size_t sentLength = 0;
  uint32_t sentTarget = 0;
  int sendCalls = 0;

  protocol.onSend([&](const OutgoingPacket& packet) {
    sendCalls++;
    sentLength = packet.length;
    sentTarget = packet.targetAddress;
    if (packet.length <= sizeof(sentData)) {
      memcpy(sentData, packet.data, packet.length);
    }
    return true;
  });

  expect(protocol.sendAnnounce(), "sendAnnounce succeeds");
  expect(sendCalls == 1, "sendAnnounce calls transport once");
  expect(sentLength == ANNOUNCE_PACKET_SIZE, "sendAnnounce sends 8 bytes");
  expect(sentTarget == BROADCAST_ADDRESS, "sendAnnounce broadcasts");

  const uint8_t expected[] = {0x07, 0x11, 0x22, 0x33, 0x44, 0x01, 0x00, 0x50};
  expect(memcmp(sentData, expected, sizeof(expected)) == 0,
         "sendAnnounce uses new 8-byte layout");

  DeviceProtocol invalidId;
  invalidId.setup(0);
  int invalidCalls = 0;
  invalidId.onSend([&](const OutgoingPacket&) {
    invalidCalls++;
    return true;
  });
  expect(!invalidId.sendAnnounce(), "sendAnnounce rejects zero device id");
  expect(invalidCalls == 0, "invalid announce is not sent");
}

static void testDecodeAnnounce() {
  const uint8_t data[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00, 0x50};
  AnnouncePacket packet;
  expect(decodeAnnouncePacket(data, sizeof(data), packet),
         "decode valid announce");
  expect(packet.deviceId == 0xA1B2C3D4, "decoded device id");
  expect(packet.kind == 1, "decoded kind");
  expect(packet.httpPort == 80, "decoded http port");

  expect(!decodeAnnouncePacket(nullptr, sizeof(data), packet),
         "decode rejects null data");
  expect(!decodeAnnouncePacket(data, sizeof(data) - 1, packet),
         "decode rejects short packet");
  uint8_t longer[9] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00, 0x50, 0x00};
  expect(!decodeAnnouncePacket(longer, sizeof(longer), packet),
         "decode rejects long packet");
  uint8_t wrongType[8] = {0x01, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00, 0x50};
  expect(!decodeAnnouncePacket(wrongType, sizeof(wrongType), packet),
         "decode rejects wrong type");
  uint8_t zeroId[8] = {0x07, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x50};
  expect(!decodeAnnouncePacket(zeroId, sizeof(zeroId), packet),
         "decode rejects zero id");
  uint8_t broadcastId[8] = {0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x50};
  expect(!decodeAnnouncePacket(broadcastId, sizeof(broadcastId), packet),
         "decode rejects broadcast id");

  const uint8_t androidData[] = {0x07, 0x11, 0x22, 0x33, 0x44, 0x02, 0x1F, 0x90};
  expect(decodeAnnouncePacket(androidData, sizeof(androidData), packet),
         "decode accepts Android kind");
  expect(packet.deviceId == 0x11223344 && packet.kind == 2 &&
             packet.httpPort == 8080,
         "decoded Android announce fields");

  uint8_t unknownKind0[8] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x00, 0x00, 0x50};
  expect(!decodeAnnouncePacket(unknownKind0, sizeof(unknownKind0), packet),
         "decode rejects kind 0");
  uint8_t unknownKind3[8] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x03, 0x00, 0x50};
  expect(!decodeAnnouncePacket(unknownKind3, sizeof(unknownKind3), packet),
         "decode rejects kind 3");
  uint8_t zeroPort[8] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00, 0x00};
  expect(!decodeAnnouncePacket(zeroPort, sizeof(zeroPort), packet),
         "decode rejects zero http port");
}

struct CallbackCounters {
  int discovered = 0;
  int lost = 0;
  int text = 0;
  int binary = 0;
  int user = 0;
};

static void attachCounters(DeviceProtocol& protocol, CallbackCounters& counters) {
  protocol.onPeerDiscovered([&](const PeerInfo&) { counters.discovered++; });
  protocol.onPeerLost([&](const PeerInfo&) { counters.lost++; });
  protocol.onTextReceived([&](uint32_t, const String&) { counters.text++; });
  protocol.onBinaryReceived(
      [&](uint32_t, const uint8_t*, size_t) { counters.binary++; });
  protocol.onUserPacket(
      [&](uint32_t, PacketType, const uint8_t*, size_t) { counters.user++; });
}

static void testReceiveAnnounce() {
  DeviceProtocol protocol;
  protocol.setup(0x01020304);
  CallbackCounters counters;
  attachCounters(protocol, counters);

  stub_millis = 1000;
  const uint8_t announce[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00, 0x50};
  protocol.handleIncomingData(0x0A000001, announce, sizeof(announce));

  expect(protocol.getPeerCount() == 1, "announce registers one peer");
  const PeerInfo* peer = protocol.getPeer(0xA1B2C3D4);
  expect(peer != nullptr, "announce peer id is parsed");
  if (peer) {
    expect(peer->address == 0x0A000001, "announce stores sender address");
    expect(peer->status == 1, "announce peer is online");
    expect(peer->lastSeen == 1000, "announce updates lastSeen");
  }
  expect(counters.discovered == 1, "announce reports discovered peer");
  expect(counters.text == 0, "announce does not call text callback");
  expect(counters.binary == 0, "announce does not call binary callback");
  expect(counters.user == 0, "announce does not call user callback");

  stub_millis = 2500;
  protocol.handleIncomingData(0x0A000002, announce, sizeof(announce));
  expect(protocol.getPeerCount() == 1, "repeat announce updates existing peer");
  peer = protocol.getPeer(0xA1B2C3D4);
  expect(peer != nullptr && peer->address == 0x0A000002,
         "repeat announce updates address");
  expect(peer != nullptr && peer->lastSeen == 2500,
         "repeat announce updates lastSeen");
  expect(counters.discovered == 1, "repeat announce does not rediscover peer");

  DeviceProtocol androidProtocol;
  androidProtocol.setup(0x01020304);
  CallbackCounters androidCounters;
  attachCounters(androidProtocol, androidCounters);

  const uint8_t androidAnnounce[] = {0x07, 0x11, 0x22, 0x33, 0x44,
                                     0x02, 0x1F, 0x90};
  androidProtocol.handleIncomingData(0x0A000004, androidAnnounce,
                                     sizeof(androidAnnounce));
  expect(androidProtocol.getPeerCount() == 1,
         "Android announce registers one peer");
  const PeerInfo* androidPeer = androidProtocol.getPeer(0x11223344);
  expect(androidPeer != nullptr, "Android announce peer id is parsed");
  if (androidPeer) {
    expect(androidPeer->address == 0x0A000004,
           "Android announce stores sender address");
    expect(androidPeer->status == 1, "Android announce peer is online");
  }
  expect(androidCounters.discovered == 1,
         "Android announce reports discovered peer");
  expect(androidCounters.text == 0 && androidCounters.binary == 0 &&
             androidCounters.user == 0,
         "Android announce does not call payload callbacks");
}

static void testIgnoreInvalidAnnounce() {
  DeviceProtocol protocol;
  protocol.setup(0x01020304);
  CallbackCounters counters;
  attachCounters(protocol, counters);

  const uint8_t shortAnnounce[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00};
  protocol.handleIncomingData(0x0A000001, shortAnnounce, sizeof(shortAnnounce));
  expect(protocol.getPeerCount() == 0, "short 0x07 is ignored");

  const uint8_t longAnnounce[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4,
                                  0x01, 0x00, 0x50, 0x00};
  protocol.handleIncomingData(0x0A000001, longAnnounce, sizeof(longAnnounce));
  expect(protocol.getPeerCount() == 0, "long 0x07 is ignored");

  const uint8_t zeroId[] = {0x07, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x50};
  protocol.handleIncomingData(0x0A000001, zeroId, sizeof(zeroId));
  expect(protocol.getPeerCount() == 0, "0x07 with zero id is ignored");

  const uint8_t broadcastId[] = {0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x50};
  protocol.handleIncomingData(0x0A000001, broadcastId, sizeof(broadcastId));
  expect(protocol.getPeerCount() == 0, "0x07 with broadcast id is ignored");

  const uint8_t kindZero[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x00, 0x00, 0x50};
  protocol.handleIncomingData(0x0A000001, kindZero, sizeof(kindZero));
  expect(protocol.getPeerCount() == 0, "0x07 with kind 0 is ignored");

  const uint8_t kindThree[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x03, 0x00, 0x50};
  protocol.handleIncomingData(0x0A000001, kindThree, sizeof(kindThree));
  expect(protocol.getPeerCount() == 0, "0x07 with kind 3 is ignored");

  const uint8_t zeroPort[] = {0x07, 0xA1, 0xB2, 0xC3, 0xD4, 0x01, 0x00, 0x00};
  protocol.handleIncomingData(0x0A000001, zeroPort, sizeof(zeroPort));
  expect(protocol.getPeerCount() == 0, "0x07 with zero port is ignored");

  // Old 5-byte announce (BINARY without payload) is no longer an announce.
  const uint8_t legacyAnnounce[] = {0x01, 0xA1, 0xB2, 0xC3, 0xD4};
  protocol.handleIncomingData(0x0A000001, legacyAnnounce,
                              sizeof(legacyAnnounce));
  expect(protocol.getPeerCount() == 0, "empty BINARY is not an announce");
  expect(counters.binary == 0, "empty BINARY does not call binary callback");

  const uint8_t garbage[] = {0x07};
  protocol.handleIncomingData(0x0A000001, garbage, sizeof(garbage));
  protocol.handleIncomingData(0x0A000001, nullptr, 0);
  protocol.handleIncomingData(0x0A000001, garbage, 0);
  expect(protocol.getPeerCount() == 0, "garbage packets are ignored");
  expect(counters.discovered == 0 && counters.text == 0 &&
             counters.binary == 0 && counters.user == 0,
         "invalid packets do not trigger callbacks");
}

static void testBinaryPayloadStillWorks() {
  DeviceProtocol protocol;
  protocol.setup(0x01020304);
  CallbackCounters counters;
  attachCounters(protocol, counters);

  uint8_t received[8] = {};
  size_t receivedLength = 0;
  protocol.onBinaryReceived([&](uint32_t, const uint8_t* data, size_t length) {
    counters.binary++;
    receivedLength = length;
    if (length <= sizeof(received)) memcpy(received, data, length);
  });

  const uint8_t binary[] = {0x01, 0xA1, 0xB2, 0xC3, 0xD4, 0xDE, 0xAD};
  protocol.handleIncomingData(0x0A000003, binary, sizeof(binary));

  expect(protocol.getPeerCount() == 1, "BINARY payload registers peer");
  expect(counters.binary == 1, "BINARY payload calls binary callback");
  expect(receivedLength == 2, "BINARY payload length preserved");
  expect(receivedLength == 2 && received[0] == 0xDE && received[1] == 0xAD,
         "BINARY payload bytes preserved");
  expect(counters.text == 0 && counters.user == 0,
         "BINARY payload does not call other callbacks");
}

int main() {
  testEncodeAnnounce();
  testSendAnnounce();
  testDecodeAnnounce();
  testReceiveAnnounce();
  testIgnoreInvalidAnnounce();
  testBinaryPayloadStillWorks();

  if (failures == 0) {
    printf("All discovery tests passed\n");
    return 0;
  }
  printf("%d discovery test(s) failed\n", failures);
  return 1;
}
