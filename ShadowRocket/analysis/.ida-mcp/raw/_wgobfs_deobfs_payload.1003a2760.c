// _wgobfs_deobfs_payload @ 0x1003a2760
__int64 __fastcall wgobfs_deobfs_payload(int8x16_t *a1, __int64 *a2, int a3)
{
  __int64 v3; // x21
  __int64 v6; // x8
  int v9; // w9
  unsigned int v10; // w10
  __int8 *v11; // x10
  int8x16_t v12; // [xsp+0h] [xbp-50h] BYREF
  char v13; // [xsp+10h] [xbp-40h]

  v3 = *a2;
  if ( (unsigned __int64)*a2 < 0x24 )
    return 0;
  sub_1003A24BC((_DWORD)a1 + 16, a3, &v12);
  a1->i8[v3 - 1] ^= v13;
  v6 = a1->u8[*a2 - 1];
  if ( (unsigned int)(v6 - 33) < 0xFFFFFFE3 || *a2 < (unsigned __int64)(v6 + 32) )
    return 0;
  *a1 = veorq_s8(*a1, v12);
  v9 = a1->u8[0];
  if ( (unsigned int)(v9 - 17) > 1 )
  {
LABEL_14:
    a1->i8[0] = v9 & 0xF;
    *a2 -= v6;
    return 1;
  }
  if ( v9 == 17 )
    v10 = 148;
  else
    v10 = 92;
  if ( *a2 == v10 + (_DWORD)v6 )
  {
    v11 = &a1->i8[v10];
    *((_QWORD *)v11 - 2) = 0;
    *((_QWORD *)v11 - 1) = 0;
    goto LABEL_14;
  }
  return 0;
}
