// _control_build_map_request_json @ 0x100399d90
__int64 __fastcall control_build_map_request_json(__int64 a1, __int64 a2)
{
  __int64 v2; // x21
  double v5; // d8
  _BYTE *v6; // x21
  const char *v7; // x8
  const char *v8; // x22
  __int128 *v9; // x23
  _BYTE *v10; // x8
  const char *v11; // x24
  __int64 v12; // x3
  __int64 v13; // x0
  _QWORD *v14; // x20
  _BYTE *v15; // x2
  _BYTE *v16; // x2
  _BYTE *v17; // x2
  unsigned __int64 v18; // x8
  _QWORD *v19; // x25
  _QWORD *v20; // x21
  __int64 v21; // x22
  __int64 v22; // x23
  int v23; // w8
  unsigned __int64 v24; // d0
  __int64 v25; // x22
  size_t v27[16]; // [xsp+0h] [xbp-380h] BYREF
  __int128 v28; // [xsp+80h] [xbp-300h] BYREF
  __int128 v29; // [xsp+90h] [xbp-2F0h]
  __int128 v30; // [xsp+A0h] [xbp-2E0h]
  __int128 v31; // [xsp+B0h] [xbp-2D0h]
  __int128 v32; // [xsp+C0h] [xbp-2C0h]
  __int128 v33; // [xsp+D0h] [xbp-2B0h]
  __int128 v34; // [xsp+E0h] [xbp-2A0h]
  __int128 v35; // [xsp+F0h] [xbp-290h]
  __int128 v36; // [xsp+100h] [xbp-280h]
  __int128 v37; // [xsp+110h] [xbp-270h]
  __int128 v38; // [xsp+120h] [xbp-260h]
  __int128 v39; // [xsp+130h] [xbp-250h]
  __int128 v40; // [xsp+140h] [xbp-240h]
  __int128 v41; // [xsp+150h] [xbp-230h]
  __int128 v42; // [xsp+160h] [xbp-220h]
  __int128 v43; // [xsp+170h] [xbp-210h]
  _BYTE v44[256]; // [xsp+188h] [xbp-1F8h] BYREF
  char v45[80]; // [xsp+288h] [xbp-F8h] BYREF
  char v46[80]; // [xsp+2D8h] [xbp-A8h] BYREF

  v2 = 0;
  if ( a1 && a2 )
  {
    if ( *(_DWORD *)a1 )
      v5 = (double)*(unsigned int *)a1;
    else
      v5 = 121.0;
    v6 = *(_BYTE **)(a1 + 24);
    if ( !v6 || !*v6 )
      v6 = (_BYTE *)sub_100399C90(v44);
    v7 = *(const char **)(a1 + 32);
    if ( v7 && !*v7 )
      v7 = 0;
    if ( v7 )
      v8 = v7;
    else
      v8 = "iOS";
    v9 = *(__int128 **)(a1 + 40);
    if ( v9 && *(_BYTE *)v9 )
    {
      v42 = 0u;
      v43 = 0u;
      v40 = 0u;
      v41 = 0u;
      v38 = 0u;
      v39 = 0u;
      v36 = 0u;
      v37 = 0u;
      v34 = 0u;
      v35 = 0u;
      v32 = 0u;
      v33 = 0u;
      v30 = 0u;
      v31 = 0u;
      v28 = 0u;
      v29 = 0u;
    }
    else
    {
      v42 = 0u;
      v43 = 0u;
      v40 = 0u;
      v41 = 0u;
      v38 = 0u;
      v39 = 0u;
      v36 = 0u;
      v37 = 0u;
      v34 = 0u;
      v35 = 0u;
      v32 = 0u;
      v33 = 0u;
      v30 = 0u;
      v31 = 0u;
      v28 = 0u;
      v29 = 0u;
      v27[0] = 256;
      v9 = &v28;
      sysctlbyname("kern.osproductversion", &v28, v27, 0, 0);
    }
    v10 = *(_BYTE **)(a1 + 48);
    if ( v10 )
    {
      v11 = "1.86.0";
      if ( *v10 && (unsigned int)(unsigned __int8)*v10 - 58 >= 0xFFFFFFF6 )
        v11 = *(const char **)(a1 + 48);
    }
    else
    {
      v11 = "1.86.0";
    }
    if ( control_format_key(v46, 0x50u, "nodekey", a2 + 96)
      && ((v12 = *(_QWORD *)(a1 + 56)) == 0 || control_format_key(v45, 0x50u, "discokey", v12))
      && (cJSON_CreateObject(), v13) )
    {
      v14 = (_QWORD *)v13;
      cJSON_AddNumberToObject(v13, (__int64)"Version", v5);
      cJSON_AddStringToObject((__int64)v14, (__int64)"NodeKey", (__int64)v46);
      if ( *(_QWORD *)(a1 + 56) )
        cJSON_AddStringToObject((__int64)v14, (__int64)"DiscoKey", (__int64)v45);
      cJSON_AddBoolToObject((__int64)v14, (__int64)"KeepAlive", *(unsigned __int8 *)(a1 + 16));
      cJSON_AddBoolToObject((__int64)v14, (__int64)"Stream", *(unsigned __int8 *)(a1 + 17));
      if ( *(_BYTE *)(a1 + 18) == 1 )
        cJSON_AddBoolToObject((__int64)v14, (__int64)"OmitPeers", 1);
      if ( *(_BYTE *)(a1 + 19) == 1 )
        cJSON_AddBoolToObject((__int64)v14, (__int64)"ReadOnly", 1);
      if ( *(_BYTE *)(a1 + 20) == 1 )
        cJSON_AddStringToObject((__int64)v14, (__int64)"Compress", (__int64)"zstd");
      v15 = *(_BYTE **)(a1 + 64);
      if ( v15 && *v15 )
      {
        cJSON_AddStringToObject((__int64)v14, (__int64)"MapSessionHandle", (__int64)v15);
        cJSON_AddNumberToObject((__int64)v14, (__int64)"MapSessionSeq", (double)*(__int64 *)(a1 + 72));
      }
      v16 = *(_BYTE **)(a1 + 112);
      if ( v16 && *v16 )
        cJSON_AddStringToObject((__int64)v14, (__int64)"TKAHead", (__int64)v16);
      v17 = *(_BYTE **)(a1 + 120);
      if ( v17 && *v17 )
      {
        cJSON_AddStringToObject((__int64)v14, (__int64)"ExitNodeID", (__int64)v17);
        cJSON_AddBoolToObject((__int64)v14, (__int64)"ExitNodeAllowLANAccess", *(unsigned __int8 *)(a1 + 128));
      }
      v18 = *(_QWORD *)(a1 + 8);
      if ( v18 )
        cJSON_AddNumberToObject((__int64)v14, (__int64)"MapRevision", (double)v18);
      v19 = cJSON_AddObjectToObject((__int64)v14, (__int64)"Hostinfo");
      cJSON_AddStringToObject((__int64)v19, (__int64)"OS", (__int64)v8);
      cJSON_AddStringToObject((__int64)v19, (__int64)"OSVersion", (__int64)v9);
      cJSON_AddStringToObject((__int64)v19, (__int64)"Hostname", (__int64)v6);
      cJSON_AddStringToObject((__int64)v19, (__int64)"IPNVersion", (__int64)v11);
      if ( *(_BYTE *)(a1 + 129) == 1 )
      {
        v20 = cJSON_AddObjectToObject((__int64)v19, (__int64)"NetInfo");
        cJSON_AddBoolToObject((__int64)v20, (__int64)"WorkingUDP", *(unsigned __int8 *)(a1 + 130));
        cJSON_AddBoolToObject((__int64)v20, (__int64)"WorkingIPv6", *(unsigned __int8 *)(a1 + 131));
        cJSON_AddBoolToObject((__int64)v20, (__int64)"OSHasIPv6", *(unsigned __int8 *)(a1 + 132));
        if ( *(_WORD *)(a1 + 134) )
          cJSON_AddNumberToObject((__int64)v20, (__int64)"PreferredDERP", (double)*(unsigned __int16 *)(a1 + 134));
      }
      if ( *(_QWORD *)(a1 + 80) )
      {
        if ( *(int *)(a1 + 88) >= 1 )
        {
          cJSON_AddArrayToObject((__int64)v14, (__int64)"Endpoints");
          if ( *(int *)(a1 + 88) >= 1 )
          {
            v21 = 0;
            v22 = 0;
            do
            {
              endpoint_format_addr(v27, 128, *(_QWORD *)(a1 + 80) + v21);
              cJSON_CreateString((__int64)v27);
              cJSON_AddItemToArray();
              ++v22;
              v21 += 120;
            }
            while ( v22 < *(int *)(a1 + 88) );
          }
        }
      }
      if ( *(_QWORD *)(a1 + 96) )
      {
        v23 = *(_DWORD *)(a1 + 104);
        if ( v23 >= 1 && v23 == *(_DWORD *)(a1 + 88) )
        {
          cJSON_AddArrayToObject((__int64)v14, (__int64)"EndpointTypes");
          if ( *(int *)(a1 + 104) >= 1 )
          {
            v25 = 0;
            do
            {
              LOBYTE(v24) = *(_BYTE *)(*(_QWORD *)(a1 + 96) + v25);
              cJSON_CreateNumber((double)v24);
              cJSON_AddItemToArray();
              ++v25;
            }
            while ( v25 < *(int *)(a1 + 104) );
          }
        }
      }
      v2 = cJSON_PrintUnformatted((__int64)v14);
      cJSON_Delete(v14);
    }
    else
    {
      return 0;
    }
  }
  return v2;
}
