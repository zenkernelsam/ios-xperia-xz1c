// -[DLWAmneziaWGObfuscator generatePacketWithBlock:] @ 0x100153410
void __cdecl -[DLWAmneziaWGObfuscator generatePacketWithBlock:](DLWAmneziaWGObfuscator *self, SEL a2, id a3)
{
  id v4; // x20
  DLWAmneziaWGJunkManager *generators; // x21
  unsigned int v6; // w22
  id v7; // x21
  _QWORD v8[4]; // [xsp+8h] [xbp-48h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( -[DLWAmneziaWGJunkManager isDefined](self->generators, "isDefined") )
  {
    generators = self->generators;
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_1001534F4;
    v8[3] = &unk_10071C838;
    v9 = objc_retain(v4);
    -[DLWAmneziaWGJunkManager generatePacketWithBlock:](generators, "generatePacketWithBlock:", v8);
    objc_release(v9);
  }
  if ( self->junkPacketCount )
  {
    v6 = 0;
    do
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWAmneziaWGObfuscator randomJunkPacket](self, "randomJunkPacket"));
      (*((void (__fastcall **)(id, id))v4 + 2))(v4, v7);
      objc_release(v7);
      ++v6;
    }
    while ( v6 < self->junkPacketCount );
  }
  objc_release(v4);
}
