// _ngtcp2_rtb_remove_early_data @ 0x100496940
char *__fastcall ngtcp2_rtb_remove_early_data(__int64 *a1, __int64 a2)
{
  char *result; // x0
  __int64 v5; // x1
  char *v6; // x8
  __int64 v7; // x9
  __int64 v8; // x21
  char *v9; // x10
  __int64 v10; // x22
  char *v11; // [xsp+0h] [xbp-30h] BYREF
  __int64 v12; // [xsp+8h] [xbp-28h]

  result = (char *)ngtcp2_ksl_begin((__int64)(a1 + 2));
  v11 = result;
  v12 = v5;
LABEL_2:
  v6 = result + 16;
  while ( 1 )
  {
    v7 = *((unsigned int *)result + 70);
    if ( v5 == v7 && !*(_QWORD *)result )
      return result;
    v8 = *(_QWORD *)&v6[8 * v5];
    if ( *(_BYTE *)(v8 + 16) == 17 )
    {
      sub_100496834(a1, *(_QWORD *)&v6[8 * v5], a2);
      if ( (unsigned int)ngtcp2_ksl_remove_hint((__int64)(a1 + 2), &v11, (__int64 *)&v11, v8 + 8) )
        sub_10052BD90();
      v10 = a1[1];
      ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(v8 + 24), *a1, a1[22]);
      *(_QWORD *)(v8 + 24) = 0;
      ngtcp2_opl_push((_QWORD *)(v10 + 56), (_QWORD *)v8);
      result = v11;
      v5 = v12;
      goto LABEL_2;
    }
    v12 = ++v5;
    if ( v5 == v7 )
    {
      v9 = *(char **)result;
      v5 = v7;
      if ( *(_QWORD *)result )
      {
        v5 = 0;
        v11 = *(char **)result;
        v12 = 0;
        result = v9;
        goto LABEL_2;
      }
    }
  }
}
