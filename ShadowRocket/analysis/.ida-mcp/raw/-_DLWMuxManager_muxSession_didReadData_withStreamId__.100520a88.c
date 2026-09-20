// -[DLWMuxManager muxSession:didReadData:withStreamId:] @ 0x100520a88 size=0xc8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMuxManager muxSession:didReadData:withStreamId:](
        DLWMuxManager *self,
        SEL a2,
        id a3,
        id a4,
        unsigned int a5)
{
  __int64 v5; // x21
  void *v7; // x19
  __int64 v8; // x0
  void *v9; // x20
  void *v10; // x21
  __int64 v11; // x0
  void *v12; // x0

  v5 = *(_QWORD *)&a5;
  v7 = (void *)sub_10000E164((int)self, (int)a2, a3);
  v8 = sub_10000E190();
  v9 = (void *)v8;
  if ( v7 )
  {
    v10 = objc_retainAutoreleasedReturnValue(
            -[NSMutableDictionary objectForKeyedSubscript:](
              objc_retainAutoreleasedReturnValue(-[DLWMuxManager connections](self, "connections")),
              "objectForKeyedSubscript:",
              objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5))));
    v11 = sub_10000E1C4(v10);
    v12 = (void *)sub_10000E188(v11);
    if ( v10 )
    {
      objc_msgSend(v7, "increaseConsumed:", objc_msgSend(v9, "length"));
      v12 = objc_msgSend(v10, "didReadData:", v9);
    }
    v8 = sub_10000E16C(v12);
  }
  sub_10000E1A0(v8);
  objc_release(v7);
}