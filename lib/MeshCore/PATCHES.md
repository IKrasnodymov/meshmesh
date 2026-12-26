Local bounds fixes (wire format unchanged):

- Utils::MACThenDecrypt rejects non-integral AES blocks and oversized input before decrypting. A valid channel HMAC does not prove ciphertext length is safe.
- Mesh::onRecvPacket checks the decrypted path and extra-type byte fit inside the authenticated plaintext before passing a return path to callbacks.

- CommonCLI::handleCommand copies command arguments into its 132-byte work buffer with StrHelper::strncpy instead of strcpy (tempradio, sensor set, set radio, set radio.extra.sf); an admin CLI line can be 160 bytes.

- Dispatcher::calcRxDelay computes the receive delay with powf instead of the double pow: the same heuristic, and the nRF52 images (1 MB flash) no longer link the double pow (about 3.5 KB). Wire format unchanged.

- BaseChatMesh::getFloodAckDelay (virtual, 200 ms by default): MeshMesh answers a flooded message a quarter of its airtime later, between the moments when neighbours relay it. Wire format unchanged.

Fixes ported by hand from meshcore-dev/MeshCore 1.18.0-1.19.0 (MIT), wire format unchanged:

- ClientACL::putClient no longer evicts an administrator: with only administrators in the table it returns NULL, and callers check it.
- Mesh: a forwarded direct ACK and multipart ACK wait getDirectRetransmitDelay like other direct packets.
- RegionMap: transport code 0 means "no region" and matches none.
- StaticPoolPacketManager: null packets and negative indexes are rejected.
- BaseChatMesh: empty contact slots are skipped when searching by hash; a group text shorter than its header is dropped; the retry of an ACK over the flood path is not suppressed.
- CommonCLI: the reply of `sensor list` is bounded by its buffer.
- helpers/ReplyEchoGuard.h (new, from 1.19.0): the repeater does not count the echo of its own reply as a new request.

Not ported on purpose: shared-login tracking and ro.password, last_req_timestamp, UTF-8 padding checks, TXT_TYPE_CLI_COMMAND and the companion CLI, MicroNMEA, the LR1110 DC-DC regulator setting (needs a board to check), 32 clients, CC310.

All other selected upstream sources retain their original implementation.
