// _control_parse_server_key @ 0x1003994b8
__int64 __fastcall control_parse_server_key(unsigned __int8 *a1, size_t a2, __int64 a3)
{
  __int64 result; // x0
  size_t v6; // x22
  unsigned int v7; // w10
  _QWORD *v9; // x20
  __int64 ObjectItem; // x21
  _BYTE *v11; // x8
  char *v12; // x23
  void *v13; // x21
  char *v14; // x0
  char *v15; // x24
  __int64 v16; // x24
  int v17; // [xsp+Ch] [xbp-44h] BYREF

  result = 0;
  if ( a2 && a1 && a3 )
  {
    v6 = a2;
    while ( 1 )
    {
      v7 = *a1;
      if ( v7 > 0x20 || ((1LL << v7) & 0x100002600LL) == 0 )
        break;
      ++a1;
      if ( !--v6 )
        return 0;
    }
    if ( v7 == 123 )
    {
      result = (__int64)cJSON_ParseWithLength(a1, v6);
      if ( result )
      {
        v9 = (_QWORD *)result;
        ObjectItem = cJSON_GetObjectItem(result, "publicKey");
        if ( !cJSON_IsString(ObjectItem) || (v11 = *(_BYTE **)(ObjectItem + 32)) == 0 || !*v11 )
          ObjectItem = cJSON_GetObjectItem((int)v9, "legacyPublicKey");
        if ( !cJSON_IsString(ObjectItem) || (v12 = *(char **)(ObjectItem + 32)) == 0 || !*v12 )
        {
          cJSON_Delete(v9);
          return 0;
        }
        v6 = strlen(*(const char **)(ObjectItem + 32));
        v13 = 0;
LABEL_24:
        if ( v6 >= 6 )
        {
          v14 = strchr(v12, 58);
          if ( v14 )
          {
            v15 = v14 + 1;
            if ( v14[1] )
            {
              v6 = strlen(v14 + 1);
              v12 = v15;
            }
          }
          if ( v6 >= 0x40 )
          {
            v16 = 0;
            while ( sscanf(v12, "%02x", &v17) == 1 )
            {
              *(_BYTE *)(a3 + v16++) = v17;
              v12 += 2;
              if ( v16 == 32 )
              {
                cJSON_Delete(v9);
                free(v13);
                return 1;
              }
            }
          }
        }
        cJSON_Delete(v9);
        free(v13);
        return 0;
      }
    }
    else
    {
      result = (__int64)malloc(v6 + 1);
      if ( result )
      {
        v13 = (void *)result;
        memcpy((void *)result, a1, v6);
        v9 = 0;
        *((_BYTE *)v13 + v6) = 0;
        v12 = (char *)v13;
        goto LABEL_24;
      }
    }
  }
  return result;
}
