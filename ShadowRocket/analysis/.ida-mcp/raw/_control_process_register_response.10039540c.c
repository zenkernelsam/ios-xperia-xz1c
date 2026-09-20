// _control_process_register_response @ 0x10039540c
__int64 __fastcall control_process_register_response(char *a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  __int64 result; // x0
  _QWORD *v6; // x0
  _QWORD *v7; // x20
  __int64 ObjectItem; // x22
  const char *v9; // x1
  void (__fastcall *v10)(_QWORD, __int64, _QWORD); // x8
  void (__fastcall *v11)(__int64, const char *); // x8
  __int64 v12; // x0
  const char *v13; // x1
  __int64 v14; // x22
  _BYTE *v15; // x8
  void (__fastcall *v16)(_QWORD, __int64, _QWORD); // x8
  __int64 v17; // x22
  void (__fastcall *v18)(__int64, __int64, _QWORD); // x8
  __int64 v19; // x0
  __int64 v20; // x1
  __int64 v21; // x22
  _BYTE *v22; // x8

  result = 0xFFFFFFFFLL;
  if ( a1 && a2 && a3 )
  {
    v6 = cJSON_ParseWithLength(a2, a3);
    if ( !v6 )
      return 0xFFFFFFFFLL;
    v7 = v6;
    ObjectItem = cJSON_GetObjectItem((int)v6, "Error");
    if ( cJSON_IsString(ObjectItem) && (v9 = *(const char **)(ObjectItem + 32)) != 0 && *v9 )
    {
      strncpy(a1 + 1068, v9, 0xFFu);
      a1[1323] = 0;
      *((_DWORD *)a1 + 10) = 5;
      a1[44] = 0;
      v10 = (void (__fastcall *)(_QWORD, __int64, _QWORD))*((_QWORD *)a1 + 1);
      if ( v10 )
        v10(*(_QWORD *)a1, 5, 0);
      v11 = (void (__fastcall *)(__int64, const char *))*((_QWORD *)a1 + 4);
      if ( !v11 )
        goto LABEL_34;
      v12 = *(_QWORD *)a1;
      v13 = *(const char **)(ObjectItem + 32);
    }
    else
    {
      v14 = cJSON_GetObjectItem((int)v7, "NodeKeySignature");
      if ( (!cJSON_IsString(v14) || (v15 = *(_BYTE **)(v14 + 32)) == 0 || !*v15)
        && (!cJSON_IsArray(v14) || (int)cJSON_GetArraySize(v14) < 1) )
      {
        v17 = cJSON_GetObjectItem((int)v7, "NodeKeyExpired");
        if ( cJSON_IsBool(v17) && cJSON_IsTrue(v17) )
        {
          *((_DWORD *)a1 + 10) = 4;
          a1[44] = 0;
          v18 = (void (__fastcall *)(__int64, __int64, _QWORD))*((_QWORD *)a1 + 1);
          if ( !v18 )
            goto LABEL_34;
          v19 = *(_QWORD *)a1;
          v20 = 4;
        }
        else
        {
          v21 = cJSON_GetObjectItem((int)v7, "AuthURL");
          if ( cJSON_IsString(v21) )
          {
            v22 = *(_BYTE **)(v21 + 32);
            if ( v22 )
            {
              if ( *v22 )
              {
                a1[1068] = 0;
                sub_1003952C0((int)a1, 1, *(char **)(v21 + 32));
                goto LABEL_34;
              }
            }
          }
          a1[1068] = 0;
          a1[128041] = 1;
          *((_DWORD *)a1 + 10) = 3;
          a1[44] = 0;
          v18 = (void (__fastcall *)(__int64, __int64, _QWORD))*((_QWORD *)a1 + 1);
          if ( !v18 )
            goto LABEL_34;
          v19 = *(_QWORD *)a1;
          v20 = 3;
        }
        v18(v19, v20, 0);
        goto LABEL_34;
      }
      strncpy(a1 + 1068, "tailnet lock node key signature is not supported", 0xFFu);
      a1[1323] = 0;
      *((_DWORD *)a1 + 10) = 5;
      a1[44] = 0;
      v16 = (void (__fastcall *)(_QWORD, __int64, _QWORD))*((_QWORD *)a1 + 1);
      if ( v16 )
        v16(*(_QWORD *)a1, 5, 0);
      v11 = (void (__fastcall *)(__int64, const char *))*((_QWORD *)a1 + 4);
      if ( !v11 )
        goto LABEL_34;
      v12 = *(_QWORD *)a1;
      v13 = "tailnet lock node key signature is not supported";
    }
    v11(v12, v13);
LABEL_34:
    cJSON_Delete(v7);
    return a3;
  }
  return result;
}
