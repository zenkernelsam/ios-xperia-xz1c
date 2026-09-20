// -[DLWUoTBackend parseWithBytes:length:] @ 0x100111584 size=0x54
bool __cdecl -[DLWUoTBackend parseWithBytes:length:](DLWUoTBackend *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  DLWUoTPacketParser *v6; // x21

  v6 = objc_retainAutoreleasedReturnValue(-[DLWUoTBackend packetParser](self, "packetParser"));
  LOBYTE(a4) = -[DLWUoTPacketParser parseWithBytes:length:](v6, "parseWithBytes:length:", a3, a4);
  objc_release(v6);
  return a4;
}