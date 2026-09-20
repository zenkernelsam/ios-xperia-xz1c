// _onig_builtin_cmp @ 0x1003e290c
__int64 __fastcall onig_builtin_cmp(__int64 a1)
{
  __int64 v2; // x20
  __int64 v3; // x0
  __int64 v4; // x25
  __int64 v5; // x9
  __int64 v6; // x8
  _OWORD *v7; // x10
  int v8; // w9
  __int64 v9; // x8
  __int64 v10; // x0
  __int64 v11; // x26
  __int64 v12; // x9
  __int64 v13; // x8
  _OWORD *v14; // x10
  int v15; // w9
  __int64 v16; // x8
  __int64 v17; // x8
  __int64 v18; // x9
  __int64 v19; // x8
  _OWORD *v20; // x10
  int v21; // w8
  _BOOL4 v22; // w9
  __int64 v23; // x0
  unsigned __int64 v24; // x21
  __int64 v25; // x23
  int v26; // w22
  int v27; // w0
  unsigned __int64 v28; // x24
  int v29; // w23
  __int64 result; // x0
  __int64 v31; // x9
  __int64 v32; // x11
  __int64 v33; // x9

  v2 = *(_QWORD *)(a1 + 16);
  v3 = onig_reg_callout_list_at(v2, *(unsigned int *)(a1 + 8));
  if ( !v3 || *(_DWORD *)(v3 + 4) != 1 )
    return 4294967266LL;
  v4 = *(_QWORD *)(v3 + 80);
  if ( *(_DWORD *)(v3 + 64) == 16 )
  {
    if ( (int)v4 < 1 )
      return 4294967266LL;
    v5 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
    v6 = *(_QWORD *)(v5 + 56) + ((*(_QWORD *)(v3 + 80) & 0x7FFFFFFFLL) << 7);
    v7 = (_OWORD *)(v6 - 128);
    if ( *(_DWORD *)(v6 - 128) != *(_DWORD *)(v5 + 48) )
    {
      *(_OWORD *)(v6 - 32) = 0u;
      *(_OWORD *)(v6 - 16) = 0u;
      *(_OWORD *)(v6 - 64) = 0u;
      *(_OWORD *)(v6 - 48) = 0u;
      *(_OWORD *)(v6 - 96) = 0u;
      *(_OWORD *)(v6 - 80) = 0u;
      *v7 = 0u;
      *(_OWORD *)(v6 - 112) = 0u;
      *(_DWORD *)v7 = *(_DWORD *)(v5 + 48);
    }
    v8 = *(_DWORD *)(v6 - 120);
    v9 = *(_QWORD *)(v6 - 112);
    if ( v8 )
      v4 = v9;
    else
      v4 = 0;
  }
  v10 = onig_reg_callout_list_at(*(_QWORD *)(a1 + 16), *(unsigned int *)(a1 + 8));
  if ( !v10 || *(_DWORD *)(v10 + 4) != 1 )
    return 4294967266LL;
  v11 = *(_QWORD *)(v10 + 112);
  if ( *(_DWORD *)(v10 + 72) == 16 )
  {
    if ( (int)v11 < 1 )
      return 4294967266LL;
    v12 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
    v13 = *(_QWORD *)(v12 + 56) + ((*(_QWORD *)(v10 + 112) & 0x7FFFFFFFLL) << 7);
    v14 = (_OWORD *)(v13 - 128);
    if ( *(_DWORD *)(v13 - 128) != *(_DWORD *)(v12 + 48) )
    {
      *(_OWORD *)(v13 - 32) = 0u;
      *(_OWORD *)(v13 - 16) = 0u;
      *(_OWORD *)(v13 - 64) = 0u;
      *(_OWORD *)(v13 - 48) = 0u;
      *(_OWORD *)(v13 - 96) = 0u;
      *(_OWORD *)(v13 - 80) = 0u;
      *v14 = 0u;
      *(_OWORD *)(v13 - 112) = 0u;
      *(_DWORD *)v14 = *(_DWORD *)(v12 + 48);
    }
    v15 = *(_DWORD *)(v13 - 120);
    v16 = *(_QWORD *)(v13 - 112);
    if ( v15 )
      v11 = v16;
    else
      v11 = 0;
  }
  v17 = *(unsigned int *)(a1 + 8);
  if ( (int)v17 < 1 )
    return 4294967266LL;
  v18 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
  v19 = *(_QWORD *)(v18 + 56) + (v17 << 7);
  v20 = (_OWORD *)(v19 - 128);
  if ( *(_DWORD *)(v19 - 128) != *(_DWORD *)(v18 + 48) )
  {
    *(_OWORD *)(v19 - 32) = 0u;
    *(_OWORD *)(v19 - 16) = 0u;
    *(_OWORD *)(v19 - 64) = 0u;
    *(_OWORD *)(v19 - 48) = 0u;
    *(_OWORD *)(v19 - 96) = 0u;
    *(_OWORD *)(v19 - 80) = 0u;
    *v20 = 0u;
    *(_OWORD *)(v19 - 112) = 0u;
    *(_DWORD *)v20 = *(_DWORD *)(v18 + 48);
  }
  if ( !*(_DWORD *)(v19 - 120) )
  {
    v23 = onig_reg_callout_list_at(*(_QWORD *)(a1 + 16), *(unsigned int *)(a1 + 8));
    if ( v23 && *(_DWORD *)(v23 + 4) == 1 )
    {
      v25 = *(_QWORD *)(v23 + 96);
      v24 = *(_QWORD *)(v23 + 104);
      v26 = (*(__int64 (__fastcall **)(__int64, unsigned __int64))(*(_QWORD *)(v2 + 96) + 32LL))(v25, v24);
      v27 = (**(__int64 (__fastcall ***)(__int64))(v2 + 96))(v25);
      v28 = v25 + v27;
      if ( v28 >= v24 )
      {
        v29 = 0;
      }
      else
      {
        v29 = (*(__int64 (__fastcall **)(__int64, unsigned __int64))(*(_QWORD *)(v2 + 96) + 32LL))(v25 + v27, v24);
        if ( v28 + (**(int (__fastcall ***)(unsigned __int64))(v2 + 96))(v28) != v24 )
          return 4294967064LL;
      }
      result = 4294967064LL;
      if ( v26 > 60 )
      {
        if ( v26 == 62 )
        {
          if ( v29 == 61 )
          {
            v21 = 5;
          }
          else
          {
            if ( v29 )
              return result;
            v21 = 3;
          }
        }
        else
        {
          if ( v26 != 61 || v29 != 61 )
            return result;
          v21 = 0;
        }
      }
      else if ( v26 == 33 )
      {
        if ( v29 != 61 )
          return result;
        v21 = 1;
      }
      else
      {
        if ( v26 != 60 )
          return result;
        if ( v29 == 61 )
        {
          v21 = 4;
        }
        else
        {
          if ( v29 )
            return result;
          v21 = 2;
        }
      }
      v31 = *(unsigned int *)(a1 + 8);
      if ( (int)v31 >= 1 )
      {
        v32 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
        v33 = *(_QWORD *)(v32 + 56) + (v31 << 7);
        *(_DWORD *)(v33 - 120) = 1;
        *(_QWORD *)(v33 - 112) = (unsigned int)v21;
        *(_QWORD *)(v33 - 104) = v24;
        *(_DWORD *)(v33 - 128) = *(_DWORD *)(v32 + 48);
        goto LABEL_24;
      }
    }
    return 4294967266LL;
  }
  v21 = *(_DWORD *)(v19 - 112);
LABEL_24:
  v22 = 0;
  if ( v21 > 2 )
  {
    switch ( v21 )
    {
      case 3:
        v22 = v4 > v11;
        break;
      case 4:
        v22 = v4 <= v11;
        break;
      case 5:
        v22 = v4 >= v11;
        break;
    }
  }
  else if ( v21 )
  {
    if ( v21 == 1 )
    {
      v22 = v4 != v11;
    }
    else if ( v21 == 2 )
    {
      v22 = v4 < v11;
    }
  }
  else
  {
    v22 = v4 == v11;
  }
  return !v22;
}
