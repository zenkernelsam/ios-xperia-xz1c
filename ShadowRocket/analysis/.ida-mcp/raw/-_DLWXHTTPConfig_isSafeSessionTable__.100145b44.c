// -[DLWXHTTPConfig isSafeSessionTable:] @ 0x100145b44 size=0xc4
bool __cdecl -[DLWXHTTPConfig isSafeSessionTable:](DLWXHTTPConfig *self, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x20
  unsigned __int8 *v5; // x0
  unsigned __int8 v6; // w8
  unsigned __int8 v7; // t1
  unsigned int v8; // w9
  bool v9; // cf
  bool v10; // w20

  v3 = objc_retain(a3);
  if ( !objc_msgSend(v3, "length")
    || (v4 = (char *)objc_msgSend(v3, "lengthOfBytesUsingEncoding:", 4), v4 != objc_msgSend(v3, "length"))
    || (v5 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v3), "UTF8String")) == 0 )
  {
LABEL_15:
    v10 = 0;
    goto LABEL_16;
  }
  if ( v4 )
  {
    do
    {
      v7 = *v5++;
      v6 = v7;
      v8 = (unsigned __int8)((v7 & 0xDF) - 65);
      v9 = (unsigned __int8)(v7 - 48) >= 0xAu && v8 >= 0x1A;
      if ( v9 && (unsigned int)v6 - 45 >= 2 && v6 != 126 && v6 != 95 )
        goto LABEL_15;
    }
    while ( --v4 );
  }
  v10 = 1;
LABEL_16:
  objc_release(v3);
  return v10;
}