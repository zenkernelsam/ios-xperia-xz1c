// -[DLWTailscaleSocket extractDestinationFromPacket:address:isV6:] @ 0x10013626c
bool __cdecl -[DLWTailscaleSocket extractDestinationFromPacket:address:isV6:](
        DLWTailscaleSocket *self,
        SEL a2,
        id a3,
        char *a4,
        bool *a5)
{
  id v7; // x19
  void *v8; // x0
  bool v9; // w22
  unsigned __int8 *v10; // x22
  int v11; // w8
  bool v12; // w23
  size_t v13; // x2
  __int64 v14; // x8

  v7 = objc_retain(a3);
  v8 = objc_msgSend(v7, "length");
  v9 = 0;
  if ( a5 && a4 && v8 )
  {
    v10 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v7), "bytes");
    v11 = *v10 >> 4;
    if ( v11 == 6 )
    {
      if ( (unsigned __int64)objc_msgSend(v7, "length") >= 0x28 )
      {
        v12 = 1;
        v13 = 16;
        v14 = 24;
        goto LABEL_10;
      }
    }
    else if ( v11 == 4 && (unsigned __int64)objc_msgSend(v7, "length") > 0x13 )
    {
      v12 = 0;
      v13 = 4;
      v14 = 16;
LABEL_10:
      memcpy(a4, &v10[v14], v13);
      *a5 = v12;
      v9 = 1;
      goto LABEL_12;
    }
    v9 = 0;
  }
LABEL_12:
  objc_release(v7);
  return v9;
}
