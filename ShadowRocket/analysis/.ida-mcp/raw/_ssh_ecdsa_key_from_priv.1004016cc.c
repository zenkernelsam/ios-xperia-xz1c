// _ssh_ecdsa_key_from_priv @ 0x1004016cc
__int64 *__fastcall ssh_ecdsa_key_from_priv(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 *v5; // x19
  int v8; // w24
  __int64 *v11; // x0
  __int64 v12; // x0
  __int64 v13; // x22
  __int64 v14; // x0
  __int64 v15; // x23
  int v16; // w24
  __int64 v17; // x24
  __int64 v18; // x0
  __int64 v19; // x23
  int v20; // w20

  v5 = 0;
  if ( a2 )
  {
    if ( a3 )
    {
      if ( a4 )
      {
        v8 = a5;
        if ( a5 )
        {
          if ( (unsigned int)(a1 - 715) < 2 || (_DWORD)a1 == 415 )
          {
            v11 = (__int64 *)calloc(1u, 0x10u);
            v5 = v11;
            if ( !v11 )
              return v5;
            *((_DWORD *)v11 + 2) = a1;
            *((_DWORD *)v11 + 3) = 1;
            v12 = sub_10026B4B8(a1);
            *v5 = v12;
            if ( v12 )
            {
              v13 = v12;
              v14 = sub_100252784(a4, v8, 0);
              if ( v14 )
              {
                v15 = v14;
                v16 = sub_10026B824(v13, v14);
                sub_100251C98(v15);
                if ( v16 )
                {
                  v17 = sub_100253984(v13);
                  v18 = sub_100269AA4();
                  if ( v18 )
                  {
                    v19 = v18;
                    if ( (unsigned int)sub_10026C294(v17, v18, a2, a3, 0) )
                    {
                      v20 = sub_10026B740(v13, v19);
                      sub_100269B98(v19);
                      if ( v20 && (unsigned int)sub_10026BB90(v13) == 1 )
                        return v5;
                    }
                    else
                    {
                      sub_100269B98(v19);
                    }
                  }
                }
              }
              sub_10026B530(v13);
            }
            free(v5);
          }
          return 0;
        }
      }
    }
  }
  return v5;
}
