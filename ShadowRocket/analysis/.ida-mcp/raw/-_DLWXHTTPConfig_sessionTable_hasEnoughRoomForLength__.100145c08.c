// -[DLWXHTTPConfig sessionTable:hasEnoughRoomForLength:] @ 0x100145c08 size=0x114
bool __cdecl -[DLWXHTTPConfig sessionTable:hasEnoughRoomForLength:](DLWXHTTPConfig *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  void *v7; // x21
  double v8; // d8
  double v9; // d10
  double v10; // d9
  unsigned int v11; // w21
  bool v12; // w21

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  if ( objc_msgSend(v5, "length")
    && (unsigned int)objc_msgSend(v6, "from")
    && (unsigned int)objc_msgSend(v6, "to")
    && (unsigned int)objc_msgSend(v6, "to") <= 0x400
    && (v7 = objc_msgSend(v5, "lengthOfBytesUsingEncoding:", 4), (unsigned int)objc_msgSend(v6, "to")) )
  {
    v8 = (double)(unsigned __int64)v7;
    v9 = 1.0;
    v10 = 0.0;
    v11 = 1;
    while ( 1 )
    {
      v9 = v9 * v8;
      if ( v11 >= (unsigned int)objc_msgSend(v6, "from") )
      {
        v10 = v10 + v9;
        if ( v10 >= 2147483650.0 )
          break;
      }
      if ( v9 >= 2147483650.0 )
        v9 = 2147483650.0;
      if ( ++v11 > (unsigned int)objc_msgSend(v6, "to") )
        goto LABEL_12;
    }
    v12 = 1;
  }
  else
  {
LABEL_12:
    v12 = 0;
  }
  objc_release(v6);
  objc_release(v5);
  return v12;
}