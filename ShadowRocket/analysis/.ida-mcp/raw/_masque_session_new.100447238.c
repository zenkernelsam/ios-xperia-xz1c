// _masque_session_new @ 0x100447238 size=0x200
unsigned __int16 *__fastcall masque_session_new(int *a1)
{
  _BYTE *v2; // x8
  int v3; // w21
  unsigned __int16 *v4; // x0
  unsigned __int16 *v5; // x19
  __int128 v6; // q1
  __int128 v7; // q1
  __int128 v8; // q0
  __int128 v9; // q0
  unsigned __int16 v10; // w23
  __int64 v11; // x1
  __int64 v12; // x20
  const char *v13; // x22
  const char *v14; // x21
  __int64 v15; // x21
  _BYTE *v16; // x8
  const char *v17; // x0
  __int64 v18; // x0
  __int64 v19; // x0
  __int64 v20; // x20
  __int64 v21; // x0
  __int64 v22; // x0
  __int64 v23; // x20
  __int64 v24; // x0
  void *v25; // x0

  if ( !a1 )
    return 0;
  v2 = (_BYTE *)*((_QWORD *)a1 + 1);
  if ( !v2 )
    return 0;
  if ( !*v2 )
    return 0;
  v3 = *a1;
  if ( (unsigned int)*a1 > 1 || !*((_QWORD *)a1 + 13) )
    return 0;
  v4 = (unsigned __int16 *)calloc(1u, 0x3F8u);
  v5 = v4;
  if ( !v4 )
    return v5;
  *((_QWORD *)v4 + 65) = -1;
  if ( !v3 )
  {
    *((_QWORD *)v4 + 85) = -1;
    *((_QWORD *)v4 + 84) = -1;
    *((_QWORD *)v4 + 83) = -1;
  }
  v6 = *((_OWORD *)a1 + 7);
  *((_OWORD *)v4 + 6) = *((_OWORD *)a1 + 6);
  *((_OWORD *)v4 + 7) = v6;
  *((_OWORD *)v4 + 8) = *((_OWORD *)a1 + 8);
  v7 = *((_OWORD *)a1 + 3);
  *((_OWORD *)v4 + 2) = *((_OWORD *)a1 + 2);
  *((_OWORD *)v4 + 3) = v7;
  v8 = *((_OWORD *)a1 + 5);
  *((_OWORD *)v4 + 4) = *((_OWORD *)a1 + 4);
  *((_OWORD *)v4 + 5) = v8;
  v9 = *((_OWORD *)a1 + 1);
  *(_OWORD *)v4 = *(_OWORD *)a1;
  *((_OWORD *)v4 + 1) = v9;
  v10 = v4[38];
  if ( v10 >= 0x4B0u )
  {
    if ( v10 > 0xFFF7u )
    {
      v11 = 4294967294LL;
LABEL_36:
      masque_set_error(v5, v11);
      masque_session_free((void **)v5);
      return 0;
    }
  }
  else
  {
    v10 = 1200;
    v4[38] = 1200;
  }
  v12 = masque_strdup(*((_QWORD *)v4 + 1));
  *((_QWORD *)v5 + 19) = v12;
  v13 = (const char *)*((_QWORD *)v5 + 3);
  if ( v13 && *v13 )
  {
    v14 = "consumer-masque.cloudflareclient.com";
    if ( strcasecmp(*((const char **)v5 + 3), "off") && strcasecmp(v13, "nosni") )
      v14 = v13;
  }
  else
  {
    v14 = "consumer-masque.cloudflareclient.com";
  }
  v15 = masque_strdup(v14);
  *((_QWORD *)v5 + 20) = v15;
  v16 = (_BYTE *)*((_QWORD *)v5 + 4);
  v17 = "https://cloudflareaccess.com";
  if ( v16 && *v16 )
    v17 = (const char *)*((_QWORD *)v5 + 4);
  v18 = masque_strdup(v17);
  *((_QWORD *)v5 + 21) = v18;
  if ( !v12 )
    goto LABEL_35;
  v11 = 4294967293LL;
  if ( !v18 || !v15 )
    goto LABEL_36;
  v19 = *((_QWORD *)v5 + 5);
  if ( v19 )
  {
    v20 = *((_QWORD *)v5 + 6);
    if ( v20 )
    {
      v21 = masque_memdup(v19, *((_QWORD *)v5 + 6));
      *((_QWORD *)v5 + 22) = v21;
      if ( !v21 )
        goto LABEL_35;
      *((_QWORD *)v5 + 23) = v20;
      *((_QWORD *)v5 + 5) = v21;
    }
  }
  v22 = *((_QWORD *)v5 + 7);
  if ( v22 )
  {
    v23 = *((_QWORD *)v5 + 8);
    if ( v23 )
    {
      v24 = masque_memdup(v22, *((_QWORD *)v5 + 8));
      *((_QWORD *)v5 + 24) = v24;
      if ( v24 )
      {
        *((_QWORD *)v5 + 25) = v23;
        *((_QWORD *)v5 + 7) = v24;
        goto LABEL_34;
      }
LABEL_35:
      v11 = 4294967293LL;
      goto LABEL_36;
    }
  }
LABEL_34:
  *((_QWORD *)v5 + 122) = v10;
  v25 = malloc(v10);
  *((_QWORD *)v5 + 121) = v25;
  if ( !v25 )
    goto LABEL_35;
  return v5;
}