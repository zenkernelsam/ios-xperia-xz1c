// -[DLWUoTBackend forwardBuffer:payload:] @ 0x1001115d8 size=0x60
void __cdecl -[DLWUoTBackend forwardBuffer:payload:](DLWUoTBackend *self, SEL a2, wa_buf_s *a3, id a4)
{
  id v6; // x21
  DLWUoTPacketParser *v7; // x20

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWUoTBackend packetParser](self, "packetParser"));
  -[DLWUoTPacketParser forwardBuffer:payload:](v7, "forwardBuffer:payload:", a3, v6);
  objc_release(v6);
  objc_release(v7);
}