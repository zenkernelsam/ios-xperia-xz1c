// +[GCDAsyncSocket connectx:address:buffer:length:] @ 0x100214a00 size=0x118
signed __int64 __cdecl +[GCDAsyncSocket connectx:address:buffer:length:](
        id a1,
        SEL a2,
        int a3,
        id a4,
        void *a5,
        unsigned __int64 a6)
{
  id v9; // x19
  void *v10; // x0
  unsigned __int64 v11; // x23
  const sockaddr *v12; // x0
  unsigned __int64 sa_len; // x8
  bool v14; // cf
  signed __int64 v15; // x20
  signed __int64 v17; // [xsp+0h] [xbp-70h] BYREF
  iovec v18; // [xsp+8h] [xbp-68h] BYREF
  sa_endpoints_t v19; // [xsp+18h] [xbp-58h] BYREF

  v9 = objc_retain(a4);
  v10 = objc_msgSend(v9, "length");
  if ( (unsigned __int64)v10 > 0xF
    && (v11 = (unsigned __int64)v10, (v12 = (const sockaddr *)objc_msgSend(objc_retainAutorelease(v9), "bytes")) != 0)
    && ((sa_len = v12->sa_len) != 0 ? (v14 = v11 >= sa_len) : (v14 = 0), v14) )
  {
    v19.sae_srcif = 0;
    v19.sae_srcaddr = 0;
    v19.sae_srcaddrlen = 0;
    v19.sae_dstaddr = v12;
    v19.sae_dstaddrlen = sa_len;
    if ( a6 )
    {
      v18.iov_base = a5;
      v18.iov_len = a6;
      v17 = 0;
      if ( connectx(a3, &v19, 0, 2u, &v18, 1u, (size_t *)&v17, 0) )
        v15 = -1;
      else
        v15 = v17;
    }
    else if ( connectx(a3, &v19, 0, 3u, 0, 0, 0, 0) )
    {
      v15 = -1;
    }
    else
    {
      v15 = 0;
    }
  }
  else
  {
    *__error() = 22;
    v15 = -1;
  }
  objc_release(v9);
  return v15;
}