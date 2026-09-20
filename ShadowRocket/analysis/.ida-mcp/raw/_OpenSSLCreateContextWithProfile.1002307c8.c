// _OpenSSLCreateContextWithProfile @ 0x1002307c8
_QWORD *__fastcall OpenSSLCreateContextWithProfile(int a1, int a2, void *a3)
{
  _QWORD *v6; // x19
  id v7; // x22
  GCDSSLSessionCache *v8; // x0
  GCDSSLSessionCache *v9; // x20
  _BOOL8 v10; // x2
  ssl_ctx_st *v11; // x0
  ssl_ctx_st *v12; // x23
  GCDSSLSessionCache *v13; // x21
  __int64 v14; // x22

  v6 = calloc(1u, 0x50u);
  *((_BYTE *)v6 + 73) = a1;
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  v9 = v8;
  *((_BYTE *)v6 + 75) = a2;
  v10 = a1 != 0;
  if ( a2 )
    v11 = -[GCDSSLSessionCache contextWithType:tlsProfile:](v8, "contextWithType:tlsProfile:", v10, v7);
  else
    v11 = -[GCDSSLSessionCache newContextWithType:tlsProfile:](v8, "newContextWithType:tlsProfile:", v10, v7);
  v12 = v11;
  objc_release(v7);
  v6[1] = v12;
  if ( a1 )
  {
    *v6 = sub_10035A968(v12);
  }
  else
  {
    v6[8] = sub_10035F0B4(v12, 1);
    *v6 = sub_10035A968(v12);
    sub_100230908(v6);
  }
  v13 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  v14 = sub_1002A2DDC(-[GCDSSLSessionCache method](v13, "method"));
  objc_release(v13);
  sub_1002A3AA8(v14, v6);
  sub_10035B988(*v6, v14, v14);
  sub_10035F014(*v6, 1, v6);
  objc_release(v9);
  return v6;
}
