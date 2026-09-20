// -[DLWTailscaleSocket updateSubnetRouteSnapshotWithNetmap:] @ 0x10012dd70
void __cdecl -[DLWTailscaleSocket updateSubnetRouteSnapshotWithNetmap:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  $49CAC6AA9F3CBD25D844FF5F21500FCD *v3; // x21
  unsigned __int64 *v4; // x20
  __int64 v5; // x19
  int v6; // w25
  $A6C11CCAD351BBCF989C7EC59166A331 *var6; // x23
  __int64 var7; // x22
  $A6C11CCAD351BBCF989C7EC59166A331 *v9; // x20
  unsigned __int8 v10; // w28
  unsigned int v11; // w10
  int v12; // w8
  _DWORD *v13; // x0
  __int64 v14; // x1
  __int64 v15; // x26
  int v16; // w27
  _DWORD *v17; // x28
  $A6C11CCAD351BBCF989C7EC59166A331 *v18; // x25
  __int64 v19; // x22
  $A6C11CCAD351BBCF989C7EC59166A331 *v20; // x21
  unsigned int v21; // w24
  unsigned int v22; // w8
  bool v23; // cc
  char *v24; // x20
  unsigned __int64 *v25; // x19
  $49CAC6AA9F3CBD25D844FF5F21500FCD *v26; // x8
  __int64 var0_low; // x9
  unsigned __int64 v28; // x2
  $49CAC6AA9F3CBD25D844FF5F21500FCD *v29; // [xsp+0h] [xbp-70h]
  $69DBF73A454DE97B11931B7142F05D42 *var1; // [xsp+10h] [xbp-60h]
  __int64 var2; // [xsp+18h] [xbp-58h]

  v3 = ($49CAC6AA9F3CBD25D844FF5F21500FCD *)a3;
  v4 = (unsigned __int64 *)self;
  if ( a3 )
  {
    if ( a3->var8 && (var2 = (unsigned int)a3->var2, (int)var2 >= 1) )
    {
      v5 = 0;
      v6 = 0;
      var1 = a3->var1;
      var6 = a3->var1[0].var6;
      do
      {
        var7 = (unsigned int)var1[v5].var7;
        v9 = var6;
        if ( (int)var7 >= 1 )
        {
          do
          {
            v10 = v9->var1;
            if ( (unsigned int)sub_100136A84(v9, a2) )
              v11 = 32;
            else
              v11 = 128;
            v12 = v11 > v10 && v10 != 0;
            v6 += v12;
            ++v9;
            --var7;
          }
          while ( var7 );
        }
        ++v5;
        var6 = ($A6C11CCAD351BBCF989C7EC59166A331 *)((char *)var6 + 976);
      }
      while ( v5 != var2 );
      if ( v6 && (v13 = calloc(1u, 18LL * v6 + 4)) != 0 )
      {
        v15 = 0;
        v16 = 0;
        v29 = ($49CAC6AA9F3CBD25D844FF5F21500FCD *)v13;
        *v13 = v6;
        v17 = v13 + 1;
        v18 = v3->var1[0].var6;
        do
        {
          v19 = (unsigned int)var1[v15].var7;
          v20 = v18;
          if ( (int)v19 >= 1 )
          {
            do
            {
              v21 = v20->var1;
              if ( (unsigned int)sub_100136A84(v20, v14) )
                v22 = 32;
              else
                v22 = 128;
              if ( v21 )
                v23 = v22 > v21;
              else
                v23 = 0;
              if ( v23 )
              {
                v24 = (char *)v17 + 18 * v16;
                *(_OWORD *)v24 = *(_OWORD *)v20->var0;
                v24[16] = v21;
                v24[17] = sub_100136A84(v20, v14) ^ 1;
                ++v16;
              }
              ++v20;
              --v19;
            }
            while ( v19 );
          }
          ++v15;
          v18 = ($A6C11CCAD351BBCF989C7EC59166A331 *)((char *)v18 + 976);
        }
        while ( v15 != var2 );
        v3 = v29;
        v4 = (unsigned __int64 *)self;
      }
      else
      {
        v3 = 0;
        v4 = (unsigned __int64 *)self;
      }
    }
    else
    {
      v3 = 0;
    }
  }
  v25 = v4 + 32939;
  v26 = ($49CAC6AA9F3CBD25D844FF5F21500FCD *)atomic_load(v4 + 32939);
  if ( v3 == v26
    || v3
    && v26
    && (var0_low = SLODWORD(v26->var0.var0), (_DWORD)var0_low == LODWORD(v3->var0.var0))
    && !memcmp((char *)&v26->var0.var0 + 4, (char *)&v3->var0.var0 + 4, 18 * var0_low) )
  {
    free(v3);
  }
  else
  {
    do
      v28 = __ldaxr(v25);
    while ( __stlxr((unsigned __int64)v3, v25) );
    objc_msgSend(v4, "retireSubnetRouteSnapshot:", v28);
  }
  objc_msgSend(v4, "reclaimRetiredSubnetRouteSnapshots");
}
