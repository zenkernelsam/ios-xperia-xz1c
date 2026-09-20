// _wireguard_base64_decode @ 0x1003ab3c0
__int64 __fastcall wireguard_base64_decode(__int64 result, __int64 a2, unsigned __int64 *a3)
{
  __int64 v5; // x21
  size_t v6; // x0
  size_t v7; // x22
  bool v8; // w26
  unsigned int v9; // w28
  __int64 v10; // x25
  char v11; // w24
  unsigned __int64 v12; // x27
  int v13; // w8
  int v14; // w1
  bool v15; // vf
  char v16; // w10
  void *v17; // x0
  int v18; // w10
  unsigned __int64 v19; // x9

  if ( !result )
    return result;
  v5 = result;
  v6 = strlen((const char *)result);
  if ( !v6 )
  {
    v19 = 0;
    result = 1;
    goto LABEL_25;
  }
  v7 = v6;
  v8 = 0;
  v9 = 0;
  v10 = 0;
  v11 = 0;
  v12 = 0;
  v13 = 3;
  while ( 1 )
  {
    v14 = *(char *)(v5 + v10);
    if ( v14 != 61 )
      break;
    v15 = __OFSUB__(v13--, 1);
    if ( v13 < 0 != v15 )
      goto LABEL_22;
    v16 = 0;
LABEL_10:
    v18 = v16 & 0x3F | (v9 << 6);
    if ( ++v11 == 4 )
    {
      v11 = 4;
      if ( *a3 < v12 || *a3 - v12 < (unsigned int)v13 )
        goto LABEL_22;
      v19 = v12 + 1;
      *(_BYTE *)(a2 + v12) = v9 >> 10;
      if ( (unsigned int)v13 < 2 )
      {
        v11 = 0;
LABEL_19:
        v18 = 0;
        goto LABEL_20;
      }
      *(_BYTE *)(a2 + v19) = (unsigned __int16)v9 >> 2;
      if ( v13 != 2 )
      {
        v11 = 0;
        v19 = v12 + 3;
        *(_BYTE *)(a2 + v12 + 2) = v18;
        goto LABEL_19;
      }
      v11 = 0;
      v18 = 0;
      v19 = v12 + 2;
    }
    else
    {
      v19 = v12;
    }
LABEL_20:
    v8 = ++v10 >= v7;
    v9 = v18;
    v12 = v19;
    if ( v7 == v10 )
      goto LABEL_23;
  }
  if ( v13 == 3 )
  {
    v17 = memchr("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/", v14, 0x41u);
    if ( v17 )
    {
      v16 = ((_BYTE)v17 - (unsigned __int8)"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/") & 0x3F;
      v13 = 3;
      goto LABEL_10;
    }
  }
LABEL_22:
  v19 = v12;
LABEL_23:
  result = v8 & (unsigned __int8)(v11 == 0);
LABEL_25:
  *a3 = v19;
  return result;
}
