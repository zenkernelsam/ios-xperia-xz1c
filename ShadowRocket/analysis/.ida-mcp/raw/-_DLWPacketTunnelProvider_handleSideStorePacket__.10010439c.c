// -[DLWPacketTunnelProvider handleSideStorePacket:] @ 0x10010439c size=0x70
void __cdecl -[DLWPacketTunnelProvider handleSideStorePacket:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  void *v4; // x20
  char *v5; // x21

  v4 = objc_msgSend(a3, "mutableCopy");
  v5 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  *(int32x2_t *)(v5 + 12) = vrev64_s32(*(int32x2_t *)(v5 + 12));
  *((_WORD *)v5 + 5) = 0;
  *((_WORD *)v5 + 5) = sub_1000210C0(v5, *v5 & 0xF);
  -[DLWPacketTunnelProvider writePacket:protocol:](self, "writePacket:protocol:", v4, 2);
  objc_release(v4);
}