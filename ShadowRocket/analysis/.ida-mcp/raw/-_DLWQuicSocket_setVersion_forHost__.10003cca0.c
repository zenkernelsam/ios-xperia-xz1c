// -[DLWQuicSocket setVersion:forHost:] @ 0x10003cca0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWQuicSocket setVersion:forHost:](DLWQuicSocket *self, SEL a2, unsigned int a3, id a4)
{
  __int64 v4; // x19
  id v6; // x22
  NSNumber *v7; // x19
  id v8; // x20

  v4 = *(_QWORD *)&a3;
  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket quicVersions](self, "quicVersions"));
  objc_msgSend(v8, "setObject:forKeyedSubscript:", v7, v6);
  objc_release(v6);
  objc_release(v8);
  objc_release(v7);
}
