// _control_process_data @ 0x100395aec
__int64 __fastcall control_process_data(__int64 *a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  __int64 result; // x0
  _QWORD *v6; // x0
  _QWORD *v7; // x21
  __int64 ObjectItem; // x22
  _BYTE *v9; // x8
  void (__fastcall *v10)(_QWORD, __int64, _QWORD); // x8
  void (__fastcall *v11)(__int64, __int64 *); // x8
  __int64 v12; // x0
  __int64 *v13; // x1
  __int64 v14; // x22
  void (__fastcall *v15)(_QWORD, __int64, _QWORD); // x8
  __int64 v16; // x22
  char *v17; // x2
  __int64 v18; // x23
  void (__fastcall *v19)(__int64, __int64, _QWORD); // x8
  __int64 v20; // x0
  __int64 v21; // x1
  _BYTE *v22; // x8
  __int64 v23; // x22
  __int64 v24; // x24
  __int64 v25; // x23

  result = 0xFFFFFFFFLL;
  if ( a1 && a2 && a3 )
  {
    v6 = cJSON_ParseWithLength(a2, a3);
    if ( !v6 )
      return 0xFFFFFFFFLL;
    v7 = v6;
    ObjectItem = cJSON_GetObjectItem((int)v6, "Error");
    if ( cJSON_IsString(ObjectItem) )
    {
      v9 = *(_BYTE **)(ObjectItem + 32);
      if ( v9 )
      {
        if ( *v9 )
        {
          *((_DWORD *)a1 + 10) = 5;
          *((_BYTE *)a1 + 44) = 0;
          v10 = (void (__fastcall *)(_QWORD, __int64, _QWORD))a1[1];
          if ( v10 )
            v10(*a1, 5, 0);
          v11 = (void (__fastcall *)(__int64, __int64 *))a1[4];
          if ( !v11 )
            goto LABEL_57;
          v12 = *a1;
          v13 = *(__int64 **)(ObjectItem + 32);
          goto LABEL_56;
        }
      }
    }
    v14 = cJSON_GetObjectItem((int)v7, "NodeKeyExpired");
    if ( cJSON_IsBool(v14) && cJSON_IsTrue(v14) )
    {
      *((_DWORD *)a1 + 10) = 4;
      *((_BYTE *)a1 + 44) = 0;
      v15 = (void (__fastcall *)(_QWORD, __int64, _QWORD))a1[1];
      if ( v15 )
        v15(*a1, 4, 0);
    }
    v16 = cJSON_GetObjectItem((int)v7, "AuthURL");
    if ( cJSON_IsString(v16) )
    {
      v17 = *(char **)(v16 + 32);
      if ( v17 )
      {
        if ( *v17 )
          sub_1003952C0((int)a1, 1, v17);
      }
    }
    v18 = cJSON_GetObjectItem((int)v7, "MachineAuthorized");
    if ( cJSON_IsBool(v18) )
    {
      if ( !cJSON_IsTrue(v18) )
      {
        if ( cJSON_IsString(v16) )
        {
          v22 = *(_BYTE **)(v16 + 32);
          if ( v22 )
          {
            if ( *v22 )
              goto LABEL_31;
          }
        }
        *((_DWORD *)a1 + 10) = 2;
        *((_BYTE *)a1 + 44) = 0;
        v19 = (void (__fastcall *)(__int64, __int64, _QWORD))a1[1];
        if ( !v19 )
          goto LABEL_31;
        v20 = *a1;
        v21 = 2;
        goto LABEL_30;
      }
      *((_BYTE *)a1 + 128041) = 1;
      *((_DWORD *)a1 + 10) = 3;
      *((_BYTE *)a1 + 44) = 0;
      v19 = (void (__fastcall *)(__int64, __int64, _QWORD))a1[1];
      if ( v19 )
      {
        v20 = *a1;
        v21 = 3;
LABEL_30:
        v19(v20, v21, 0);
      }
    }
LABEL_31:
    v23 = cJSON_GetObjectItem((int)v7, "NetMap");
    if ( !v23 )
      v23 = cJSON_GetObjectItem((int)v7, "MapResponse");
    if ( !cJSON_IsObject(v23) )
      v23 = (__int64)v7;
    v24 = cJSON_GetObjectItem(v23, "KeepAlive");
    v25 = cJSON_GetObjectItem(v23, "type");
    if ( cJSON_IsBool(v24) && cJSON_IsTrue(v24) )
      goto LABEL_57;
    if ( cJSON_IsString(v25) )
    {
      if ( strcmp(*(const char **)(v25 + 32), "netmap") )
      {
LABEL_57:
        cJSON_Delete(v7);
        return a3;
      }
    }
    else if ( !cJSON_HasObjectItem(v23, "Peers")
           && !cJSON_HasObjectItem(v23, "SelfNode")
           && !cJSON_HasObjectItem(v23, "Node")
           && !cJSON_HasObjectItem(v23, "PeersChanged")
           && !cJSON_HasObjectItem(v23, "PeersRemoved")
           && !cJSON_HasObjectItem(v23, "PeersChangedPatch")
           && !cJSON_HasObjectItem(v23, "PeerSeenChange")
           && !cJSON_HasObjectItem(v23, "OnlineChange")
           && !cJSON_HasObjectItem(v23, "DERPMap")
           && !cJSON_HasObjectItem(v23, "PacketFilter")
           && !cJSON_HasObjectItem(v23, "PacketFilters")
           && !cJSON_HasObjectItem(v23, "DNSConfig") )
    {
      goto LABEL_57;
    }
    if ( (a1[16005] & 1) == 0 )
      bzero(a1 + 170, 0x1EED8u);
    sub_100395EA4(a1, v23);
    *((_BYTE *)a1 + 128040) = 1;
    v11 = (void (__fastcall *)(__int64, __int64 *))a1[2];
    if ( !v11 )
      goto LABEL_57;
    v12 = *a1;
    v13 = a1 + 170;
LABEL_56:
    v11(v12, v13);
    goto LABEL_57;
  }
  return result;
}
