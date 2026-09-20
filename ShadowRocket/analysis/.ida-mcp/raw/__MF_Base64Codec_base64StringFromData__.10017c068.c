// +[MF_Base64Codec base64StringFromData:] @ 0x10017c068
id __cdecl +[MF_Base64Codec base64StringFromData:](id a1, SEL a2, id a3)
{
  id v3; // x19
  unsigned __int64 v4; // x0
  unsigned __int64 v5; // x23
  size_t v6; // x22
  unsigned __int64 v7; // x8
  __int64 v8; // x21
  char *v9; // x0
  char *v10; // x20
  char *v11; // x0
  __int64 v12; // x9
  __int64 v13; // x10
  unsigned __int8 *v14; // x11
  _BYTE *v15; // x12
  unsigned __int64 v16; // x13
  unsigned __int64 v17; // x14
  unsigned __int64 v18; // x15
  unsigned int v19; // t1
  __int64 v20; // x10
  __int64 v21; // x9
  unsigned int v22; // w11
  unsigned __int64 v23; // x9
  char v24; // w12
  char *v25; // x10
  void *v26; // x21

  v3 = objc_retain(a3);
  v4 = (unsigned __int64)objc_msgSend(v3, "length");
  v5 = v4;
  if ( v4 > 0xBFFFFFFFFFFFFFF9LL
    || ((v6 = *(_QWORD *)&aAbcdefghijklmn_11[8 * (v4 % 3) + 64], !(v4 % 3)) ? (v7 = v4 / 3) : (v7 = v4 / 3 + 1),
        v8 = 4 * v7,
        (v9 = (char *)malloc(4 * v7)) == 0) )
  {
    v26 = 0;
    goto LABEL_20;
  }
  v10 = v9;
  v11 = (char *)objc_msgSend(objc_retainAutorelease(v3), "bytes");
  if ( v5 < 3 )
  {
    v21 = 0;
    v20 = 0;
  }
  else
  {
    v12 = 0;
    v13 = 0;
    v14 = (unsigned __int8 *)(v11 + 2);
    v15 = v10 + 3;
    v16 = v5;
    do
    {
      v17 = *(v14 - 2);
      v18 = *(v14 - 1);
      v19 = *v14;
      v14 += 3;
      *(v15 - 3) = aAbcdefghijklmn_11[v17 >> 2];
      LOBYTE(v17) = aAbcdefghijklmn_11[(v18 >> 4) & 0xFFFFFFFFFFFFFFCFLL | (16 * (v17 & 3))];
      LOBYTE(v18) = aAbcdefghijklmn_11[((unsigned __int64)v19 >> 6) & 0xFFFFFFFFFFFFFFC3LL | (4 * (v18 & 0xF))];
      *(v15 - 2) = v17;
      LOBYTE(v17) = aAbcdefghijklmn_11[v19 & 0x3F];
      v16 -= 3LL;
      v13 -= 4;
      *(v15 - 1) = v18;
      *v15 = v17;
      v15 += 4;
      v12 -= 3;
    }
    while ( v16 > 2 );
    v20 = -v13;
    v21 = -v12;
  }
  if ( v5 - v21 == 1 )
  {
    v22 = 0;
    goto LABEL_15;
  }
  if ( v5 - v21 == 2 )
  {
    v22 = (unsigned __int8)v11[v21 + 1];
LABEL_15:
    v23 = (unsigned __int8)v11[v21];
    v24 = aAbcdefghijklmn_11[v23 >> 2];
    v25 = &v10[v20];
    LOBYTE(v23) = aAbcdefghijklmn_11[(v22 >> 4) & 0xFFFFFFCF | (16 * (v23 & 3))];
    *v25 = v24;
    v25[1] = v23;
    v25[2] = aAbcdefghijklmn_11[4 * (v22 & 0xF)];
  }
  if ( v5 % 3 )
    memset(&v10[v8 - v6], 61, v6);
  v26 = objc_msgSend(
          objc_alloc((Class)&OBJC_CLASS___NSString),
          "initWithBytesNoCopy:length:encoding:freeWhenDone:",
          v10,
          v8,
          1,
          1);
LABEL_20:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v26);
}
