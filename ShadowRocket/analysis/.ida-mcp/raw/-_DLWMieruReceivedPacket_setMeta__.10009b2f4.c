// -[DLWMieruReceivedPacket setMeta:] @ 0x10009b2f4
void __cdecl -[DLWMieruReceivedPacket setMeta:](
        DLWMieruReceivedPacket *self,
        SEL a2,
        $993F955CB88D8405B38E71BDEEC0F076 *a3)
{
  __int128 v3; // q0

  v3 = *(_OWORD *)&a3->var0;
  *(_QWORD *)&self->_meta.windowSize = *(_QWORD *)&a3->var6;
  *(_OWORD *)&self->_meta.valid = v3;
}
