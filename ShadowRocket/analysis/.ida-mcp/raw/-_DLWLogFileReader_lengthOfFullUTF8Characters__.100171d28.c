// -[DLWLogFileReader lengthOfFullUTF8Characters:] @ 0x100171d28
unsigned __int64 __cdecl -[DLWLogFileReader lengthOfFullUTF8Characters:](DLWLogFileReader *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  void *v5; // x20
  _BYTE *v6; // x0
  __int64 v7; // x8
  char *v8; // x10
  char v9; // w9
  unsigned __int64 v10; // x20
  unsigned __int64 v11; // x9

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3 && objc_msgSend(v3, "length") )
  {
    v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
    v6 = objc_msgSend(v4, "length");
    v7 = 0;
    if ( (unsigned __int64)v6 >= 4 )
      v8 = v6 - 4;
    else
      v8 = 0;
    do
    {
      if ( &v6[v7] <= v8 )
      {
        v10 = (unsigned __int64)v6;
        goto LABEL_20;
      }
      v9 = v6[(_QWORD)v5 - 1 + v7--];
    }
    while ( (v9 & 0xC0) == 0x80 );
    v10 = (unsigned __int64)&v6[v7];
    if ( v9 < 0 )
    {
      if ( (v9 & 0xE0) == 0xC0 )
      {
        v11 = 2;
      }
      else if ( (v9 & 0xF0) == 0xE0 )
      {
        v11 = 3;
      }
      else
      {
        if ( (v9 & 0xF8) != 0xF0 )
          goto LABEL_20;
        v11 = 4;
      }
    }
    else
    {
      v11 = 1;
    }
    if ( -v7 >= v11 )
      v10 = (unsigned __int64)v6;
  }
  else
  {
    v10 = 0;
  }
LABEL_20:
  objc_release(v4);
  return v10;
}
