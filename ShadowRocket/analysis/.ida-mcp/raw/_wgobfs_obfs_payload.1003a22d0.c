// _wgobfs_obfs_payload @ 0x1003a22d0
__int64 __fastcall wgobfs_obfs_payload(unsigned __int8 *a1, unsigned __int64 *a2, int a3)
{
  char v6; // w8
  int v7; // w25
  unsigned __int64 v8; // x23
  unsigned int v10; // w26
  __int64 v11; // x8
  size_t v12; // x22
  __int64 v14; // x8
  __int64 v15; // x8
  __int128 v16; // [xsp+0h] [xbp-A0h] BYREF
  int8x16_t v17; // [xsp+10h] [xbp-90h] BYREF
  char v18; // [xsp+20h] [xbp-80h]
  _BYTE v19[32]; // [xsp+30h] [xbp-70h] BYREF
  unsigned __int8 v20; // [xsp+50h] [xbp-50h]

  v16 = *((_OWORD *)a1 + 1);
  v6 = v16;
  LOBYTE(v16) = v16 + 42;
  v7 = *a1;
  v8 = *a2;
  if ( v7 == 4 && v8 == 32 )
  {
    LOBYTE(v16) = v6 + 43;
    sub_1003A24BC((int)&v16, a3, &v17);
    if ( v17.u8[0] > 0x32u )
      return 0;
  }
  if ( v8 <= 0xC8 )
    v10 = 32;
  else
    v10 = 8;
LABEL_8:
  LOBYTE(v16) = v16 + 1;
  sub_1003A24BC((int)&v16, a3, v19);
  v11 = 48;
  while ( 1 )
  {
    v12 = *((unsigned __int8 *)&v16 + v11);
    if ( v12 >= 4 && (unsigned int)v12 <= v10 )
      break;
    if ( ++v11 == 80 )
      goto LABEL_8;
  }
  v20 = *((_BYTE *)&v16 + v11);
  if ( v7 == 1 )
  {
    v14 = 148;
LABEL_20:
    if ( v8 == v14 && !*(_DWORD *)&a1[v8 - 16] )
    {
      LOBYTE(v16) = v16 + 1;
      sub_1003A24BC((int)&v16, a3, &a1[v8 - 16]);
      *a1 |= 0x10u;
      v8 = *a2;
    }
    goto LABEL_23;
  }
  if ( v7 == 2 )
  {
    v14 = 92;
    goto LABEL_20;
  }
LABEL_23:
  memcpy(&a1[v8], v19, v12);
  sub_1003A24BC((_DWORD)a1 + 16, a3, &v17);
  v15 = v20;
  a1[*a2 - 1 + v20] = v18 ^ v20;
  *(int8x16_t *)a1 = veorq_s8(*(int8x16_t *)a1, v17);
  *a2 += v15;
  return 1;
}
