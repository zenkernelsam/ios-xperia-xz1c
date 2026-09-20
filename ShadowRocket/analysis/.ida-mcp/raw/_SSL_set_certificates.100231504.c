// _SSL_set_certificates @ 0x100231504
__int64 __fastcall SSL_set_certificates(__int64 a1, void *a2)
{
  void *v3; // x19
  void *v4; // x20
  void *v5; // x22
  __int64 v6; // x3
  __int64 v7; // x4
  __int64 v8; // x5
  __int64 v9; // x6
  __int64 v10; // x7
  __int64 v11; // x23
  void *v12; // x23
  void *v13; // x24
  __int64 v15; // [xsp+0h] [xbp-40h]
  void *v16; // [xsp+8h] [xbp-38h]
  void *v17; // [xsp+10h] [xbp-30h]
  __int64 v18; // [xsp+18h] [xbp-28h]

  if ( a2 )
  {
    v3 = objc_retain(a2);
    if ( objc_msgSend(v3, "count") == (void *)2 )
    {
      v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "firstObject"));
      v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "lastObject"));
      v11 = SSL_set_pkcs12_certificate(a1, v4, v5, v6, v7, v8, v9, v10, v15, v16, v17, v18);
    }
    else
    {
      if ( objc_msgSend(v3, "count") != (void *)3 )
      {
        v11 = 4294957488LL;
        goto LABEL_12;
      }
      v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "firstObject"));
      v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectAtIndex:", 1));
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "lastObject"));
      v13 = objc_msgSend(v12, "intValue");
      objc_release(v12);
      v11 = 4294957488LL;
      if ( (unsigned int)sub_10035036C(
                           a1,
                           objc_msgSend(objc_retainAutorelease(v4), "bytes"),
                           (int)objc_msgSend(v4, "length")) == 1 )
      {
        if ( (unsigned int)sub_100361D2C(
                             v13,
                             a1,
                             objc_msgSend(objc_retainAutorelease(v5), "bytes"),
                             objc_msgSend(v5, "length")) == 1 )
          v11 = 0;
        else
          v11 = 4294957488LL;
      }
    }
    objc_release(v5);
    objc_release(v4);
LABEL_12:
    objc_release(v3);
    return v11;
  }
  return 4294957488LL;
}
