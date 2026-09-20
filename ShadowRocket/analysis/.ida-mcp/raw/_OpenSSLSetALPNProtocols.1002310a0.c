// _OpenSSLSetALPNProtocols @ 0x1002310a0
__int64 __fastcall OpenSSLSetALPNProtocols(
        _QWORD *a1,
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
        __int64 a13,
        __int64 a14)
{
  void *v15; // x0
  __int64 v16; // x2
  __int64 v17; // x3
  __int64 v18; // x4
  __int64 v19; // x5
  __int64 v20; // x6
  __int64 v21; // x7
  void *v22; // x19
  id v23; // x21
  __int64 v24; // x21
  __int64 v26; // x0
  void *v27; // x0
  void *v28; // x22
  __int64 v29; // x26
  void *i; // x27
  void *v31; // x23
  __int64 v32; // x24
  id v33; // x0
  __int128 v34; // [xsp+0h] [xbp-120h] BYREF
  __int128 v35; // [xsp+10h] [xbp-110h]
  __int128 v36; // [xsp+20h] [xbp-100h]
  __int128 v37; // [xsp+30h] [xbp-F0h]
  __int128 v38[4]; // [xsp+40h] [xbp-E0h] BYREF
  __int64 v39; // [xsp+80h] [xbp-A0h]
  __int64 v40; // [xsp+88h] [xbp-98h]
  __int64 v41; // [xsp+90h] [xbp-90h]
  __int64 v42; // [xsp+98h] [xbp-88h]
  __int64 v43; // [xsp+A0h] [xbp-80h]
  __int64 v44; // [xsp+A8h] [xbp-78h]
  __int64 v45; // [xsp+B0h] [xbp-70h]
  __int64 v46; // [xsp+B8h] [xbp-68h]
  __int64 v47; // [xsp+C0h] [xbp-60h]
  __int64 v48; // [xsp+C8h] [xbp-58h]
  __int64 v49; // [xsp+D0h] [xbp-50h]
  __int64 v50; // [xsp+D8h] [xbp-48h]
  __int64 v51; // [xsp+E0h] [xbp-40h]
  __int64 v52; // [xsp+E8h] [xbp-38h]
  __int64 v53; // [xsp+F0h] [xbp-30h]
  __int64 v54; // [xsp+F8h] [xbp-28h]
  __int64 v55; // [xsp+100h] [xbp-20h]

  v15 = objc_retain(a2);
  v22 = v15;
  if ( *((_BYTE *)a1 + 73) )
  {
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "firstObject"));
    *((_BYTE *)a1 + 72) = (unsigned __int8)objc_msgSend(v23, "isEqualToString:", CFSTR("h2"));
LABEL_3:
    objc_release(v23);
    goto LABEL_4;
  }
  v24 = SSL_set_alpn_protos_array(
          *a1,
          v15,
          v16,
          v17,
          v18,
          v19,
          v20,
          v21,
          v34,
          v35,
          v36,
          v37,
          v38[0],
          v38[1],
          v38[2],
          v38[3],
          v39,
          v40,
          v41,
          v42,
          v43,
          v44,
          v45,
          v46,
          v47,
          v48,
          v49,
          v50,
          v51,
          v52,
          v53,
          v54,
          v55);
  if ( (_DWORD)v24 )
    goto LABEL_6;
  v26 = sub_10035F0B4(a1[1], 1);
  if ( v26 && *(_BYTE *)(v26 + 57) == 1 )
  {
    v36 = 0u;
    v37 = 0u;
    v34 = 0u;
    v35 = 0u;
    v23 = objc_retain(v22);
    v27 = objc_msgSend(v23, "countByEnumeratingWithState:objects:count:", &v34, (char *)v38 + 8, 16);
    if ( v27 )
    {
      v28 = v27;
      v29 = *(_QWORD *)v35;
      do
      {
        for ( i = 0; i != v28; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v35 != v29 )
            objc_enumerationMutation(v23);
          v31 = *(void **)(*((_QWORD *)&v34 + 1) + 8LL * (_QWORD)i);
          v32 = *a1;
          v33 = objc_retainAutorelease(v31);
          sub_10035E9E8(v32, objc_msgSend(v33, "UTF8String", (_QWORD)v34), objc_msgSend(v31, "length"), 0, 0);
        }
        v28 = objc_msgSend(v23, "countByEnumeratingWithState:objects:count:", &v34, (char *)v38 + 8, 16);
      }
      while ( v28 );
    }
    goto LABEL_3;
  }
LABEL_4:
  v24 = 0;
LABEL_6:
  objc_release(v22);
  return v24;
}
