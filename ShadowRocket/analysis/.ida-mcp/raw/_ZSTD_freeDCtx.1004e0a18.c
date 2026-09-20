// _ZSTD_freeDCtx @ 0x1004e0a18
__int64 __fastcall ZSTD_freeDCtx(__int64 result)
{
  __int64 v1; // x19
  void (__fastcall *v2)(__int64); // x22
  __int64 v3; // x20
  void **v4; // x21

  if ( !result )
    return result;
  v1 = result;
  if ( *(_QWORD *)(result + 30168) )
    return -64;
  v2 = *(void (__fastcall **)(__int64))(result + 30136);
  v3 = *(_QWORD *)(result + 30144);
  ZSTD_freeDDict(*(void ***)(result + 30184));
  *(_DWORD *)(v1 + 30208) = 0;
  *(_OWORD *)(v1 + 30184) = 0u;
  if ( *(_QWORD *)(v1 + 30240) )
  {
    if ( v2 )
      v2(v3);
    else
      free(*(void **)(v1 + 30240));
  }
  *(_QWORD *)(v1 + 30240) = 0;
  v4 = *(void ***)(v1 + 30216);
  if ( v4 )
  {
    if ( *v4 )
    {
      if ( v2 )
      {
        v2(v3);
LABEL_13:
        ((void (__fastcall *)(__int64, void **))v2)(v3, v4);
LABEL_16:
        *(_QWORD *)(v1 + 30216) = 0;
        goto LABEL_17;
      }
      free(*v4);
    }
    else if ( v2 )
    {
      goto LABEL_13;
    }
    free(v4);
    goto LABEL_16;
  }
LABEL_17:
  if ( v2 )
    ((void (__fastcall *)(__int64, __int64))v2)(v3, v1);
  else
    free((void *)v1);
  return 0;
}
