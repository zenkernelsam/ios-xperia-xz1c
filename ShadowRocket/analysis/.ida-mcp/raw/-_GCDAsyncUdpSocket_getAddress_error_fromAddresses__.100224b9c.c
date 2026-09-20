// -[GCDAsyncUdpSocket getAddress:error:fromAddresses:] @ 0x100224b9c
int __cdecl -[GCDAsyncUdpSocket getAddress:error:fromAddresses:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id *a3,
        id *a4,
        id a5)
{
  id v8; // x19
  void *v9; // x0
  void *v10; // x23
  char v11; // w25
  char v12; // w20
  __int64 v13; // x26
  void *i; // x21
  unsigned int v15; // w0
  unsigned __int16 config; // w8
  const __CFString *v17; // x2
  unsigned int flags; // w8
  id v19; // x25
  void *v20; // x0
  void *v21; // x26
  id v22; // x23
  id v23; // x24
  __int64 v24; // x20
  int v25; // w28
  void *j; // x21
  void *v27; // x27
  id v28; // x0
  void *v29; // x22
  id v30; // x0
  int v31; // w25
  unsigned int v33; // w8
  _BOOL4 v34; // w9
  int v35; // w8
  int v36; // w8
  void *v37; // x0
  id v38; // x0
  id v39; // x0
  id *v40; // [xsp+0h] [xbp-1F0h]
  id *v41; // [xsp+8h] [xbp-1E8h]
  __int128 v42; // [xsp+10h] [xbp-1E0h] BYREF
  __int128 v43; // [xsp+20h] [xbp-1D0h]
  __int128 v44; // [xsp+30h] [xbp-1C0h]
  __int128 v45; // [xsp+40h] [xbp-1B0h]
  __int128 v46; // [xsp+50h] [xbp-1A0h] BYREF
  __int128 v47; // [xsp+60h] [xbp-190h]
  __int128 v48; // [xsp+70h] [xbp-180h]
  __int128 v49; // [xsp+80h] [xbp-170h]
  _BYTE v50[128]; // [xsp+90h] [xbp-160h] BYREF
  _BYTE v51[128]; // [xsp+110h] [xbp-E0h] BYREF

  v8 = objc_retain(a5);
  v46 = 0u;
  v47 = 0u;
  v48 = 0u;
  v49 = 0u;
  v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
  if ( v9 )
  {
    v10 = v9;
    v11 = 0;
    v12 = 0;
    v13 = *(_QWORD *)v47;
    do
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v47 != v13 )
          objc_enumerationMutation(v8);
        v15 = (unsigned int)objc_msgSend(
                              -[GCDAsyncUdpSocket class](self, "class"),
                              "familyFromAddress:",
                              *(_QWORD *)(*((_QWORD *)&v46 + 1) + 8LL * (_QWORD)i));
        if ( v15 == 30 )
        {
          v11 = 1;
        }
        else if ( v15 == 2 )
        {
          v12 = 1;
        }
      }
      v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
    }
    while ( v10 );
  }
  else
  {
    v11 = 0;
    v12 = 0;
  }
  config = self->config;
  if ( (config & 1) != 0 && (v11 & 1) == 0 )
  {
    v17 = CFSTR("IPv4 has been disabled and DNS lookup found no IPv6 address(es).");
LABEL_38:
    v28 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket otherError:](self, "otherError:", v17));
    v29 = v28;
    if ( a3 )
      *a3 = 0;
    if ( a4 )
    {
      v30 = objc_retainAutorelease(v28);
      v31 = 0;
      *a4 = v29;
    }
    else
    {
      v31 = 0;
    }
    goto LABEL_43;
  }
  if ( !(((config & 2) == 0) | v12 & 1) )
  {
    v17 = CFSTR("IPv6 has been disabled and DNS lookup found no IPv4 address(es).");
    goto LABEL_38;
  }
  flags = self->flags;
  if ( !(((flags & 0x40) == 0) | v11 & 1) )
  {
    v17 = CFSTR("IPv4 has been deactivated due to bind/connect, and DNS lookup found no IPv6 address(es).");
    goto LABEL_38;
  }
  if ( !(((flags & 0x80) == 0) | v12 & 1) )
  {
    v17 = CFSTR("IPv6 has been deactivated due to bind/connect, and DNS lookup found no IPv4 address(es).");
    goto LABEL_38;
  }
  v40 = a3;
  v41 = a4;
  v44 = 0u;
  v45 = 0u;
  v42 = 0u;
  v43 = 0u;
  v19 = objc_retain(v8);
  v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v42, v50, 16);
  if ( v20 )
  {
    v21 = v20;
    v22 = 0;
    v23 = 0;
    v24 = *(_QWORD *)v43;
    v25 = 1;
    do
    {
      for ( j = 0; j != v21; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v43 != v24 )
          objc_enumerationMutation(v19);
        v27 = *(void **)(*((_QWORD *)&v42 + 1) + 8LL * (_QWORD)j);
        if ( (unsigned int)objc_msgSend(-[GCDAsyncUdpSocket class](self, "class", v40), "familyFromAddress:", v27) == 2 )
        {
          if ( !v22 )
          {
            v22 = objc_retain(v27);
            if ( v23 )
              goto LABEL_45;
            v25 = 1;
          }
        }
        else if ( !v23 )
        {
          v23 = objc_retain(v27);
          if ( v22 )
            goto LABEL_45;
          v25 = 0;
        }
      }
      v21 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v42, v50, 16);
    }
    while ( v21 );
  }
  else
  {
    v22 = 0;
    v23 = 0;
    v25 = 1;
  }
LABEL_45:
  objc_release(v19);
  v33 = self->config;
  v34 = (v33 & 4) == 0;
  if ( !v22 )
    v34 = 1;
  if ( !v23 )
    v34 = 0;
  v35 = (v23 != 0) & (v33 >> 3);
  if ( !v22 )
    v35 = 1;
  v36 = v35 | v25 ^ 1;
  if ( (v34 & v36) != 0 )
    v37 = v23;
  else
    v37 = v22;
  if ( (v34 & v36) != 0 )
    v31 = 30;
  else
    v31 = 2;
  v38 = objc_retain(v37);
  v29 = v38;
  if ( v40 )
  {
    v39 = objc_retainAutorelease(v38);
    *v40 = v29;
  }
  if ( v41 )
    *v41 = 0;
  objc_release(v23);
  objc_release(v22);
LABEL_43:
  objc_release(v29);
  objc_release(v8);
  return v31;
}
