// _ZSTD_decompressContinue @ 0x1004e14f0
__int64 __fastcall ZSTD_decompressContinue(__int64 a1, char *a2, size_t a3, _DWORD *a4, size_t a5)
{
  size_t v5; // x20
  unsigned int *v10; // x25
  unsigned __int64 v11; // x10
  unsigned __int64 v12; // x8
  int v13; // w8
  unsigned __int64 v14; // x21
  unsigned int v15; // w8
  unsigned __int64 v17; // x0
  int v18; // w8
  int v19; // w8
  __int64 v20; // x2
  unsigned __int64 v21; // x0
  size_t v22; // x8
  __int64 v23; // x8
  _DWORD v24[3]; // [xsp+4h] [xbp-4Ch] BYREF

  v5 = a5;
  v10 = (unsigned int *)(a1 + 29944);
  if ( (unsigned int)(*(_DWORD *)(a1 + 29996) - 3) >= 2 )
  {
    v12 = *(_QWORD *)(a1 + 29920);
  }
  else
  {
    if ( *(_QWORD *)(a1 + 29920) >= a5 )
      v11 = a5;
    else
      v11 = *(_QWORD *)(a1 + 29920);
    if ( v11 <= 1 )
      v11 = 1;
    if ( *(_DWORD *)(a1 + 29992) )
      v12 = *(_QWORD *)(a1 + 29920);
    else
      v12 = v11;
  }
  if ( v12 != a5 )
    return -72;
  ZSTD_checkContinuity(a1, a2, a3);
  *(_QWORD *)(a1 + 29976) += v5;
  v13 = v10[13];
  v14 = -1;
  if ( v13 <= 2 )
  {
    if ( v13 )
    {
      if ( v13 == 1 )
      {
        memcpy((void *)(a1 + 95940 + *(_QWORD *)(a1 + 30096) - v5), a4, v5);
        v21 = sub_1004E195C(a1, a1 + 95940, *(_QWORD *)(a1 + 30096));
        if ( v21 > 0xFFFFFFFFFFFFFF88LL )
          return v21;
        v14 = 0;
        *(_QWORD *)(a1 + 29920) = 3;
        v19 = 2;
      }
      else
      {
        if ( v13 != 2 )
          return v14;
        v17 = ZSTD_getcBlockSize(a4, 3, v24);
        v14 = v17;
        if ( v17 > 0xFFFFFFFFFFFFFF88LL )
          return v14;
        if ( v17 > *v10 )
          return -20;
        *(_QWORD *)(a1 + 29920) = v17;
        v18 = v24[1];
        v10[12] = v24[0];
        *(_QWORD *)(a1 + 30160) = v24[2];
        if ( v17 )
        {
          if ( v18 )
            v19 = 4;
          else
            v19 = 3;
        }
        else if ( v18 )
        {
          v19 = v10[4];
          if ( v19 )
          {
            *(_QWORD *)(a1 + 29920) = 4;
            v19 = 5;
          }
          else
          {
            *(_QWORD *)(a1 + 29920) = 0;
          }
        }
        else
        {
          *(_QWORD *)(a1 + 29920) = 3;
          v19 = 2;
        }
        v14 = 0;
      }
    }
    else
    {
      v20 = v10[40];
      if ( (_DWORD)v20 || *a4 >> 4 != 25481893 )
      {
        v14 = sub_1004E0B00(a4, v5, v20);
        *(_QWORD *)(a1 + 30096) = v14;
        if ( v14 <= 0xFFFFFFFFFFFFFF88LL )
        {
          memcpy((void *)(a1 + 95940), a4, v5);
          *(_QWORD *)(a1 + 29920) = v14 - v5;
          v10[13] = 1;
          return 0;
        }
        return v14;
      }
      memcpy((void *)(a1 + 95940), a4, v5);
      v14 = 0;
      *(_QWORD *)(a1 + 29920) = 8 - v5;
      v19 = 6;
    }
    goto LABEL_44;
  }
  if ( v13 > 5 )
  {
    if ( v13 != 6 )
    {
      if ( v13 != 7 )
        return v14;
      goto LABEL_37;
    }
    memcpy((void *)(a1 - v5 + 95948), a4, v5);
    v14 = 0;
    *(_QWORD *)(a1 + 29920) = *(unsigned int *)(a1 + 95944);
    v19 = 7;
LABEL_44:
    v10[13] = v19;
    return v14;
  }
  if ( (unsigned int)(v13 - 3) >= 2 )
  {
    if ( v13 != 5 )
      return v14;
    if ( v10[42] && *a4 != (unsigned int)ZSTD_XXH64_digest((_QWORD *)(a1 + 30008)) )
      return -22;
LABEL_37:
    v14 = 0;
    *(_QWORD *)(a1 + 29920) = 0;
    v10[13] = 0;
    return v14;
  }
  v15 = v10[12];
  if ( v15 )
  {
    if ( v15 == 1 )
    {
      v5 = *(_QWORD *)(a1 + 30160);
      if ( v5 <= a3 )
      {
        if ( a2 )
        {
          memset(a2, *(unsigned __int8 *)a4, *(_QWORD *)(a1 + 30160));
        }
        else if ( v5 )
        {
          v5 = -74;
        }
        else
        {
          v5 = 0;
        }
      }
      else
      {
        v5 = -70;
      }
LABEL_61:
      v22 = 0;
      *(_QWORD *)(a1 + 29920) = 0;
      v14 = v5;
      if ( v5 <= 0xFFFFFFFFFFFFFF88LL )
        goto LABEL_62;
      return v14;
    }
    if ( v15 == 2 )
    {
      v5 = ZSTD_decompressBlock_internal(a1, a2, a3, a4, v5, 1);
      goto LABEL_61;
    }
    return -20;
  }
  if ( v5 <= a3 )
  {
    if ( a2 )
    {
      memmove(a2, a4, v5);
      if ( v5 > 0xFFFFFFFFFFFFFF88LL )
        return v5;
    }
    else if ( v5 )
    {
      return -74;
    }
    v22 = *(_QWORD *)(a1 + 29920) - v5;
    *(_QWORD *)(a1 + 29920) = v22;
LABEL_62:
    if ( v5 > *v10 )
      return -20;
    *(_QWORD *)(a1 + 29984) += v5;
    if ( v10[42] )
    {
      ZSTD_XXH64_update(a1 + 30008, a2, v5);
      v22 = *(_QWORD *)(a1 + 29920);
    }
    *(_QWORD *)(a1 + 29888) = &a2[v5];
    if ( !v22 )
    {
      if ( v10[13] == 4 )
      {
        v23 = *(_QWORD *)(a1 + 29928);
        if ( v23 != -1 && *(_QWORD *)(a1 + 29984) != v23 )
          return -20;
        if ( v10[4] )
        {
          *(_QWORD *)(a1 + 29920) = 4;
          v10[13] = 5;
        }
        else
        {
          *(_QWORD *)(a1 + 29920) = 0;
          v10[13] = 0;
        }
      }
      else
      {
        v10[13] = 2;
        *(_QWORD *)(a1 + 29920) = 3;
      }
    }
    return v5;
  }
  return -70;
}
