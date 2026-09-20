// -[DLWServer forwardRawPacket:] @ 0x100023afc
void __cdecl -[DLWServer forwardRawPacket:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x20
  DLWLowSocket *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](self, "lowSocket"));
  -[DLWLowSocket forwardRawPacket:](v5, "forwardRawPacket:", v4);
  objc_release(v4);
  objc_release(v5);
}
