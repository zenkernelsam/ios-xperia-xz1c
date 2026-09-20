// _control_build_register_request_json @ 0x1003999b0
__int64 __fastcall control_build_register_request_json(__int64 a1, __int64 a2)
{
  __int64 v2; // x20
  unsigned int v5; // w8
  double v6; // d8
  _BYTE *v7; // x20
  const char *v8; // x8
  const char *v9; // x22
  const char *v10; // x8
  int v11; // w10
  const char *v12; // x21
  __int64 v13; // x24
  __int64 v14; // x3
  __int64 v15; // x25
  __int64 v16; // x3
  __int64 v17; // x8
  __int64 v18; // x0
  _QWORD *v19; // x23
  __int64 v20; // x8
  _BYTE *v21; // x2
  _QWORD *v22; // x24
  _BYTE *v23; // x8
  _QWORD *v24; // x0
  _BYTE v26[256]; // [xsp+8h] [xbp-248h] BYREF
  char v27[80]; // [xsp+108h] [xbp-148h] BYREF
  char v28[80]; // [xsp+158h] [xbp-F8h] BYREF
  char v29[80]; // [xsp+1A8h] [xbp-A8h] BYREF

  v2 = 0;
  if ( !a1 || !a2 )
    return v2;
  v5 = *(_DWORD *)(a1 + 68);
  if ( v5 )
    v6 = (double)v5;
  else
    v6 = 121.0;
  v7 = *(_BYTE **)a1;
  if ( !*(_QWORD *)a1 || !*v7 )
    v7 = (_BYTE *)sub_100399C90(v26);
  v8 = *(const char **)(a1 + 8);
  if ( v8 && !*v8 )
    v8 = 0;
  if ( v8 )
    v9 = v8;
  else
    v9 = "iOS";
  v10 = *(const char **)(a1 + 24);
  if ( v10 )
  {
    v11 = *(unsigned __int8 *)v10;
    if ( (unsigned int)(v11 - 58) < 0xFFFFFFF6 )
      v10 = "1.86.0";
    if ( v11 )
      v12 = v10;
    else
      v12 = "1.86.0";
  }
  else
  {
    v12 = "1.86.0";
  }
  v13 = *(_QWORD *)(a1 + 48);
  if ( *(_QWORD *)(a1 + 40) )
    v14 = *(_QWORD *)(a1 + 40);
  else
    v14 = a2 + 96;
  v15 = *(_QWORD *)(a1 + 56);
  if ( !control_format_key(v29, 0x50u, "nodekey", v14) )
    return 0;
  v16 = v15 ? v15 : a2 + 32;
  if ( !control_format_key(v27, 0x50u, "mkey", v16) )
    return 0;
  if ( v13 )
  {
    v17 = 0;
    while ( !*(_BYTE *)(v13 + v17) )
    {
      if ( ++v17 == 32 )
        goto LABEL_36;
    }
    if ( !control_format_key(v28, 0x50u, "nodekey", v13) )
      return 0;
  }
LABEL_36:
  cJSON_CreateObject();
  if ( !v18 )
    return 0;
  v19 = (_QWORD *)v18;
  cJSON_AddNumberToObject(v18, (__int64)"Version", v6);
  cJSON_AddStringToObject((__int64)v19, (__int64)"NodeKey", (__int64)v29);
  if ( v13 )
  {
    v20 = 0;
    while ( !*(_BYTE *)(v13 + v20) )
    {
      if ( ++v20 == 32 )
        goto LABEL_44;
    }
    cJSON_AddStringToObject((__int64)v19, (__int64)"OldNodeKey", (__int64)v28);
  }
LABEL_44:
  cJSON_AddBoolToObject((__int64)v19, (__int64)"Ephemeral", *(unsigned __int8 *)(a1 + 64));
  cJSON_AddStringToObject((__int64)v19, (__int64)"MachineKey", (__int64)v27);
  v21 = *(_BYTE **)(a1 + 32);
  if ( v21 && *v21 )
    cJSON_AddStringToObject((__int64)v19, (__int64)"Followup", (__int64)v21);
  v22 = cJSON_AddObjectToObject((__int64)v19, (__int64)"Hostinfo");
  cJSON_AddStringToObject((__int64)v22, (__int64)"OS", (__int64)v9);
  cJSON_AddStringToObject((__int64)v22, (__int64)"Hostname", (__int64)v7);
  cJSON_AddStringToObject((__int64)v22, (__int64)"IPNVersion", (__int64)v12);
  v23 = *(_BYTE **)(a1 + 16);
  if ( v23 && *v23 )
  {
    v24 = cJSON_AddObjectToObject((__int64)v19, (__int64)"Auth");
    cJSON_AddStringToObject((__int64)v24, (__int64)"AuthKey", *(_QWORD *)(a1 + 16));
  }
  v2 = cJSON_PrintUnformatted((__int64)v19);
  cJSON_Delete(v19);
  return v2;
}
