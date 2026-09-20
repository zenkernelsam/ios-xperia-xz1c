// -[DLWKcpSession .cxx_destruct] @ 0x100170f48 size=0x198
void __cdecl -[DLWKcpSession .cxx_destruct](DLWKcpSession *self, SEL a2)
{
  DLWKcpSession *v2; // x19
  void *p_shards; // [xsp+8h] [xbp-18h] BYREF

  v2 = self;
  objc_storeStrong((id *)&self->_streams, 0);
  objc_storeStrong((id *)&v2->_writer, 0);
  objc_storeStrong((id *)&v2->_reader, 0);
  objc_storeStrong((id *)&v2->_hopTimer, 0);
  objc_storeStrong((id *)&v2->_flushTimer, 0);
  objc_storeStrong((id *)&v2->_writeSource, 0);
  objc_storeStrong((id *)&v2->_readSource, 0);
  objc_storeStrong((id *)&v2->pendingPackets, 0);
  objc_storeStrong((id *)&v2->writeQueue, 0);
  objc_storeStrong((id *)&v2->kcpBuffer, 0);
  objc_storeStrong((id *)&v2->preBuffer, 0);
  objc_storeStrong((id *)&v2->currentWrite, 0);
  objc_storeStrong((id *)&v2->block, 0);
  p_shards = &v2->shards;
  sub_100171244(&p_shards);
  v2 = (DLWKcpSession *)((char *)v2 + 1696);
  p_shards = &v2->packetIndex;
  sub_100171244(&p_shards);
  p_shards = &v2->super._delegate;
  sub_100171244(&p_shards);
  p_shards = &v2->super._server;
  sub_100171244(&p_shards);
  p_shards = &v2->super._window;
  sub_100171244(&p_shards);
  p_shards = v2;
  sub_1001712B4(&p_shards);
}