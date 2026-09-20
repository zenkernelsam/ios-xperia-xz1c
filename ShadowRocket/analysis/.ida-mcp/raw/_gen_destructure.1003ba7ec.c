// _gen_destructure @ 0x1003ba7ec
__int64 *__fastcall gen_destructure(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 *a5, __int64 a6)
{
  __int64 *v7; // x23
  __int64 v10; // x24
  __int64 v11; // x25
  __int64 *v12; // x22
  __int64 v13; // x0
  __int64 v14; // x1
  __int64 *v15; // x26
  __int64 v16; // x0
  __int64 v17; // x1
  __int64 v18; // x0
  __int64 v19; // x1
  __int64 *v20; // x23
  __int64 *v21; // x24
  __int64 v22; // x0
  __int64 v23; // x1
  __int64 *v24; // x23
  __int64 *v25; // x24
  __int64 v26; // x0
  __int64 v27; // x1
  __int64 v29; // [xsp+0h] [xbp-60h] BYREF
  __int64 v30; // [xsp+8h] [xbp-58h]
  __int64 *v31; // [xsp+10h] [xbp-50h] BYREF
  __int64 *v32; // [xsp+18h] [xbp-48h]

  v7 = a5;
  v10 = a2;
  v11 = a1;
  v29 = a1;
  v30 = a2;
  if ( a5 )
  {
    if ( *((_DWORD *)a5 + 4) == 35 )
    {
      v12 = (__int64 *)*a5;
      if ( *a5 )
      {
        v12[1] = 0;
        *a5 = 0;
        if ( !a3 )
          goto LABEL_13;
      }
      else
      {
        a6 = 0;
        if ( !a3 )
        {
LABEL_13:
          gen_op_simple(1u);
          v31 = v7;
          v32 = v7;
          block_append(&v31, v16, v17);
          v7 = v31;
          v15 = v32;
          goto LABEL_14;
        }
      }
    }
    else
    {
      v12 = a5;
      v7 = 0;
      if ( !a3 )
        goto LABEL_13;
    }
  }
  else
  {
    v12 = 0;
    if ( !a3 )
      goto LABEL_13;
  }
  if ( *(_DWORD *)(a3 + 16) != 40 )
    goto LABEL_13;
  gen_op_simple(1u);
  block_append(&v29, v13, v14);
  v11 = v29;
  v10 = v30;
  v15 = v7;
LABEL_14:
  gen_subexp(v11, v10);
  v31 = v7;
  v32 = v15;
  block_append(&v31, v18, v19);
  v20 = v31;
  v21 = v32;
  gen_op_simple(5u);
  v31 = v20;
  v32 = v21;
  block_append(&v31, v22, v23);
  v24 = v31;
  v25 = v32;
  v26 = sub_1003B9C98(a3, a4, v12, a6);
  v31 = v24;
  v32 = v25;
  block_append(&v31, v26, v27);
  return v31;
}
