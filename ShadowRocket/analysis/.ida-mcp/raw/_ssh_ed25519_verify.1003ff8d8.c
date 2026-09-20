// _ssh_ed25519_verify @ 0x1003ff8d8
__int64 __fastcall ssh_ed25519_verify(_QWORD *a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 v5; // x21
  __int64 v10; // x0
  __int64 v11; // x23

  v5 = 0xFFFFFFFFLL;
  if ( a1 )
  {
    if ( a3 == 64 )
    {
      if ( a4 )
      {
        if ( a2 )
        {
          if ( *a1 )
          {
            v10 = sub_100267FF8();
            if ( v10 )
            {
              v11 = v10;
              if ( (int)sub_100268ABC(v10, 0, 0, 0, *a1) >= 1 )
              {
                if ( (unsigned int)sub_100269060(v11, a2, 64, a4, a5) == 1 )
                  v5 = 0;
                else
                  v5 = 0xFFFFFFFFLL;
              }
              sub_100268100(v11);
            }
          }
        }
      }
    }
  }
  return v5;
}
