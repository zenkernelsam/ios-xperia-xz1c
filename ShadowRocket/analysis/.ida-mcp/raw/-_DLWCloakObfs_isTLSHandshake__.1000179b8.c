// -[DLWCloakObfs isTLSHandshake:] @ 0x1000179b8
bool __cdecl -[DLWCloakObfs isTLSHandshake:](DLWCloakObfs *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x8
  __int64 v5; // x20
  unsigned __int64 v6; // x21
  __int64 v7; // x8
  __int64 v8; // x21
  unsigned __int64 v9; // x20
  bool v10; // w20
  __int64 v12; // x8
  unsigned __int16 v13; // [xsp+Eh] [xbp-22h] BYREF

  v3 = objc_retain(a3);
  v13 = 0;
  if ( (unsigned __int64)objc_msgSend(v3, "length") < 5 )
    goto LABEL_5;
  objc_msgSend(v3, "getBytes:range:", &v13, 3, 2);
  v4 = bswap32(v13) >> 16;
  v13 = v4;
  if ( v4 + 5 > (unsigned __int64)objc_msgSend(v3, "length") )
    goto LABEL_5;
  v5 = v13;
  v6 = v13 + 10LL;
  if ( v6 <= (unsigned __int64)objc_msgSend(v3, "length")
    && (objc_msgSend(v3, "getBytes:range:", &v13, v5 + 8, 2),
        v7 = bswap32(v13) >> 16,
        v13 = v7,
        v8 = v7 + v5,
        v9 = v7 + v5 + 15,
        v9 <= (unsigned __int64)objc_msgSend(v3, "length")) )
  {
    objc_msgSend(v3, "getBytes:range:", &v13, v8 + 13, 2);
    v12 = bswap32(v13) >> 16;
    v13 = v12;
    v10 = v9 + v12 == (_QWORD)objc_msgSend(v3, "length");
  }
  else
  {
LABEL_5:
    v10 = 0;
  }
  objc_release(v3);
  return v10;
}
