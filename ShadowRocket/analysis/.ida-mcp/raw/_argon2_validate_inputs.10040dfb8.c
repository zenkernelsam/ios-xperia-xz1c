// _argon2_validate_inputs @ 0x10040dfb8
__int64 __fastcall argon2_validate_inputs(__int64 a1)
{
  __int64 result; // x0
  unsigned int v3; // w9
  unsigned int v4; // w9
  unsigned int v5; // w10
  unsigned int v6; // w8

  if ( !a1 )
    return 4294967271LL;
  if ( !*(_QWORD *)a1 )
    return 0xFFFFFFFFLL;
  if ( *(_DWORD *)(a1 + 8) < 0x10u )
    return 4294967294LL;
  if ( !*(_QWORD *)(a1 + 16) && *(_DWORD *)(a1 + 24) )
    return 4294967278LL;
  v3 = *(_DWORD *)(a1 + 40);
  if ( *(_QWORD *)(a1 + 32) )
  {
    if ( v3 >= 8 )
    {
      if ( *(_QWORD *)(a1 + 48) || !*(_DWORD *)(a1 + 56) )
      {
        if ( *(_QWORD *)(a1 + 64) || !*(_DWORD *)(a1 + 72) )
        {
          v4 = *(_DWORD *)(a1 + 84);
          if ( v4 )
          {
            if ( HIBYTE(v4) )
            {
              return 4294967279LL;
            }
            else
            {
              v5 = *(_DWORD *)(a1 + 80);
              result = 4294967282LL;
              if ( v5 >= 8 && v5 >= 8 * v4 )
              {
                if ( *(_DWORD *)(a1 + 76) )
                {
                  v6 = *(_DWORD *)(a1 + 88);
                  if ( v6 )
                  {
                    if ( HIBYTE(v6) )
                      return 4294967267LL;
                    else
                      return 0;
                  }
                  else
                  {
                    return 4294967268LL;
                  }
                }
                else
                {
                  return 4294967284LL;
                }
              }
            }
          }
          else
          {
            return 4294967280LL;
          }
        }
        else
        {
          return 4294967275LL;
        }
      }
      else
      {
        return 4294967276LL;
      }
    }
    else
    {
      return 4294967290LL;
    }
  }
  else if ( v3 )
  {
    return 4294967277LL;
  }
  else
  {
    return 4294967290LL;
  }
  return result;
}
