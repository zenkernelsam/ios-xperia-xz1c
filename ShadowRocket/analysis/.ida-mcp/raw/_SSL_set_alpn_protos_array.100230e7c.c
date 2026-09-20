// _SSL_set_alpn_protos_array @ 0x100230e7c
__int64 __fastcall SSL_set_alpn_protos_array(
        __int64 a1,
        void *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10,
        __int128 a11,
        __int128 a12,
        __int128 a13,
        __int128 a14,
        __int128 a15,
        __int128 a16,
        __int64 a17,
        __int64 a18,
        __int64 a19,
        __int64 a20,
        __int64 a21,
        __int64 a22,
        __int64 a23,
        __int64 a24,
        __int64 a25,
        __int64 a26,
        __int64 a27,
        __int64 a28,
        __int64 a29,
        __int64 a30,
        __int64 a31,
        __int64 a32,
        __int64 a33)
{
  void *v34; // x19
  void *v35; // x0
  void *v36; // x21
  int v37; // w22
  __int64 v38; // x23
  void *i; // x24
  __int64 v40; // x20
  _BYTE *v41; // x21
  id v42; // x22
  void *v43; // x23
  int v44; // w25
  __int64 v45; // x26
  void *j; // x27
  void *v47; // x24
  __int64 v48; // x28
  __int128 v50; // [xsp+0h] [xbp-1E0h] BYREF
  __int128 v51; // [xsp+10h] [xbp-1D0h]
  __int128 v52; // [xsp+20h] [xbp-1C0h]
  __int128 v53; // [xsp+30h] [xbp-1B0h]
  __int128 v54; // [xsp+40h] [xbp-1A0h] BYREF
  __int128 v55; // [xsp+50h] [xbp-190h]
  __int128 v56; // [xsp+60h] [xbp-180h]
  __int128 v57; // [xsp+70h] [xbp-170h]
  _BYTE v58[128]; // [xsp+80h] [xbp-160h] BYREF
  _BYTE v59[128]; // [xsp+100h] [xbp-E0h] BYREF

  v34 = objc_retain(a2);
  v54 = 0u;
  v55 = 0u;
  v56 = 0u;
  v57 = 0u;
  v35 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v54, v59, 16);
  if ( !v35 )
    goto LABEL_9;
  v36 = v35;
  v37 = 0;
  v38 = *(_QWORD *)v55;
  do
  {
    for ( i = 0; i != v36; i = (char *)i + 1 )
    {
      if ( *(_QWORD *)v55 != v38 )
        objc_enumerationMutation(v34);
      v37 += (unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v54 + 1) + 8LL * (_QWORD)i), "length") + 1;
    }
    v36 = objc_msgSend(v34, "countByEnumeratingWithState:objects:count:", &v54, v59, 16);
  }
  while ( v36 );
  if ( v37 >= 2 )
  {
    v41 = malloc(v37 & 0x7FFFFFFF);
    v50 = 0u;
    v51 = 0u;
    v52 = 0u;
    v53 = 0u;
    v42 = objc_retain(v34);
    v43 = objc_msgSend(v42, "countByEnumeratingWithState:objects:count:", &v50, v58, 16);
    if ( v43 )
    {
      v44 = 0;
      v45 = *(_QWORD *)v51;
      do
      {
        for ( j = 0; j != v43; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v51 != v45 )
            objc_enumerationMutation(v42);
          v47 = *(void **)(*((_QWORD *)&v50 + 1) + 8LL * (_QWORD)j);
          v48 = v44 + 1LL;
          v41[v44] = (unsigned __int8)objc_msgSend(v47, "length", (_QWORD)v50);
          memcpy(
            &v41[v48],
            objc_msgSend(objc_retainAutorelease(v47), "UTF8String"),
            (size_t)objc_msgSend(v47, "length"));
          v44 = v48 + (unsigned int)objc_msgSend(v47, "length");
        }
        v43 = objc_msgSend(v42, "countByEnumeratingWithState:objects:count:", &v50, v58, 16);
      }
      while ( v43 );
      v43 = (void *)v44;
    }
    objc_release(v42);
    v40 = sub_10035E7D0(a1, v41, v43);
    free(v41);
  }
  else
  {
LABEL_9:
    v40 = 0;
  }
  objc_release(v34);
  return v40;
}
