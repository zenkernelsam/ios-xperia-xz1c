// _control_get_send_data @ 0x1003975e4
__int64 __fastcall control_get_send_data(__int64 a1)
{
  __int64 v1; // x20
  __int64 v2; // x22
  __int64 v3; // x0
  _QWORD *v4; // x19
  _QWORD *v5; // x20
  __int64 v6; // x0
  __int64 v7; // x23
  __int64 v8; // x20
  _BYTE v10[128]; // [xsp+8h] [xbp-B8h] BYREF

  v1 = a1;
  if ( a1 )
  {
    v2 = a1 + 126976;
    if ( *(_BYTE *)(a1 + 128041) == 1 && *(_DWORD *)(a1 + 40) == 3 )
    {
      cJSON_CreateObject();
      v4 = (_QWORD *)v3;
      cJSON_AddStringToObject(v3, (__int64)"type", (__int64)"poll");
      cJSON_AddNumberToObject((__int64)v4, (__int64)"MapRevision", (double)*(unsigned __int64 *)(v1 + 128032));
      if ( *(_BYTE *)(v1 + 128043) )
      {
        cJSON_AddStringToObject((__int64)v4, (__int64)"ExitNodeID", v1 + 128043);
        cJSON_AddBoolToObject((__int64)v4, (__int64)"ExitNodeAllowLANAccess", *(unsigned __int8 *)(v1 + 128107));
      }
      v5 = cJSON_AddObjectToObject((__int64)v4, (__int64)"Hostinfo");
      cJSON_AddBoolToObject((__int64)v5, (__int64)"CanDisco", 1);
      cJSON_AddStringToObject((__int64)v5, (__int64)"OS", (__int64)"custom-c");
      *(_BYTE *)(v2 + 1065) = 0;
      if ( !v4 )
        return 0;
    }
    else
    {
      if ( *(_BYTE *)(a1 + 128042) != 1 || *(_DWORD *)(a1 + 40) != 3 )
        return 0;
      cJSON_CreateObject();
      v4 = (_QWORD *)v6;
      cJSON_AddStringToObject(v6, (__int64)"type", (__int64)"update_endpoints");
      cJSON_AddArrayToObject((__int64)v4, (__int64)"Endpoints");
      if ( *(int *)(v1 + 129072) >= 1 )
      {
        v7 = 0;
        v8 = v1 + 128112;
        do
        {
          endpoint_format_addr(v10, 128, v8);
          cJSON_CreateString((__int64)v10);
          cJSON_AddItemToArray();
          ++v7;
          v8 += 120;
        }
        while ( v7 < *(int *)(v2 + 2096) );
      }
      *(_BYTE *)(v2 + 1066) = 0;
      if ( !v4 )
        return 0;
    }
    v1 = cJSON_PrintUnformatted((__int64)v4);
    cJSON_Delete(v4);
  }
  return v1;
}
