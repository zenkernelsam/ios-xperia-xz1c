// _SSL_set_pkcs12_certificate @ 0x10023132c
__int64 __fastcall SSL_set_pkcs12_certificate(
        __int64 a1,
        void *a2,
        void *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        void *a10,
        void *a11,
        __int64 a12)
{
  void *v14; // x19
  void *v15; // x20
  __int64 v16; // x0
  __int64 v17; // x22
  void *v18; // x23
  int v19; // w0
  __int64 v20; // x25
  __int64 v21; // x23
  __int64 v22; // x0
  __int64 v23; // x22
  _QWORD v25[2]; // [xsp+8h] [xbp-58h] BYREF
  __int64 v26; // [xsp+18h] [xbp-48h] BYREF

  v14 = objc_retain(a2);
  v15 = objc_retain(a3);
  if ( !v14 )
    goto LABEL_17;
  v26 = 0;
  v16 = sub_1002EBC50();
  if ( !v16 )
    goto LABEL_17;
  v17 = v16;
  if ( objc_msgSend(v15, "length") )
    v18 = objc_msgSend(objc_retainAutorelease(v15), "UTF8String");
  else
    v18 = 0;
  v25[0] = objc_msgSend(objc_retainAutorelease(v14), "bytes");
  v25[1] = objc_msgSend(v14, "length");
  if ( !(unsigned int)sub_1002E36D4(&v26, v17, v25, v18) )
  {
    sub_1002A65A8(v17);
LABEL_17:
    v23 = 4294957488LL;
    goto LABEL_18;
  }
  v19 = sub_1002EBC68(v17);
  if ( v26 && v19 >= 1 )
  {
    v20 = (v19 & 0x7FFFFFFF) + 1LL;
    while ( 1 )
    {
      v21 = sub_1002EBD10(v17, v20 - 2);
      v22 = sub_1002FF964(v21, v26);
      if ( (_DWORD)v22 )
        break;
      sub_1002C902C(v22);
      if ( (unsigned __int64)--v20 <= 1 )
        goto LABEL_12;
    }
    sub_1002EC0B8(v17, v20 - 2);
    sub_1002EBDD0(v17, sub_1002334F0, sub_10030A26C);
    if ( v21 )
    {
      if ( (int)sub_100369204(a1, v21) < 1 )
      {
        v23 = 4294957488LL;
      }
      else
      {
        v23 = 4294957488LL;
        if ( (int)sub_100361C68(a1, v26) >= 1 )
        {
          if ( (unsigned int)sub_10035D2D4(a1) )
            v23 = 0;
          else
            v23 = 4294957488LL;
        }
      }
      sub_10030A26C(v21);
      goto LABEL_14;
    }
  }
  else
  {
LABEL_12:
    sub_1002EBDD0(v17, sub_1002334F0, sub_10030A26C);
  }
  v23 = 4294957488LL;
LABEL_14:
  if ( v26 )
    sub_1002CA1D0(v26);
LABEL_18:
  objc_release(v15);
  objc_release(v14);
  return v23;
}
