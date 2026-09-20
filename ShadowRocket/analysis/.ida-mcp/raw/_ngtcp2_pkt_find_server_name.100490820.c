// _ngtcp2_pkt_find_server_name @ 0x100490820
__int64 __fastcall ngtcp2_pkt_find_server_name(unsigned __int16 **a1, __int64 *a2)
{
  __int64 v2; // x2
  unsigned __int16 *v5; // x8
  __int16 *v6; // x1
  unsigned __int16 *uint16be; // x0
  unsigned __int64 v8; // x10
  __int64 result; // x0
  unsigned __int16 *v10; // x10
  unsigned __int16 *v11; // x9
  unsigned __int64 v12; // x10
  unsigned __int16 *v13; // x0
  int v14; // w8
  unsigned __int16 *v16; // x8
  unsigned __int16 *v17; // x8
  unsigned __int16 *v18; // x1
  unsigned __int16 *v19; // x0
  unsigned __int16 *v20; // x8
  __int16 v21; // [xsp+6h] [xbp-3Ah] BYREF
  __int16 v22; // [xsp+8h] [xbp-38h] BYREF
  unsigned __int16 v23; // [xsp+Ah] [xbp-36h] BYREF
  unsigned int v24; // [xsp+Ch] [xbp-34h] BYREF
  _QWORD v25[2]; // [xsp+10h] [xbp-30h] BYREF
  unsigned __int16 *uint24be; // [xsp+20h] [xbp-20h]
  unsigned __int16 *v27; // [xsp+28h] [xbp-18h]

  v2 = a2[1];
  if ( !v2 )
    sub_10052B390();
  ngtcp2_buf_init(v25, *a2, v2);
  v5 = uint24be;
  v27 = (unsigned __int16 *)((char *)v27 + a2[1]);
  if ( (unsigned __int64)((char *)v27 - (char *)uint24be) >= 4 )
  {
    v6 = (__int16 *)((char *)uint24be + 1);
    uint24be = (unsigned __int16 *)((char *)uint24be + 1);
    if ( *(_BYTE *)v5 == 1 )
    {
      uint24be = (unsigned __int16 *)ngtcp2_get_uint24be((__int64)&v24, v6);
      ngtcp2_buf_trunc((__int64)v25, v24);
      if ( (unsigned __int64)((char *)v27 - (char *)uint24be) >= 2 )
      {
        uint16be = ngtcp2_get_uint16be(&v22, uint24be);
        if ( v22 == 771 && (unsigned __int64)((char *)v27 - (char *)uint16be) >= 0x20 && v27 != uint16be + 16 )
        {
          v8 = *((unsigned __int8 *)uint16be + 32);
          if ( (char *)v27 - ((char *)uint16be + 33) >= v8 )
          {
            uint24be = (unsigned __int16 *)((char *)uint16be + v8 + 33);
            if ( !(unsigned int)sub_100490A48(v25) )
            {
              v10 = uint24be;
              if ( v27 != uint24be )
              {
                v11 = (unsigned __int16 *)((char *)uint24be + 1);
                uint24be = v11;
                v12 = *(unsigned __int8 *)v10;
                if ( (char *)v27 - (char *)v11 >= v12 )
                {
                  uint24be = (unsigned __int16 *)((char *)v11 + v12);
                  if ( (unsigned __int64)((char *)v27 - ((char *)v11 + v12)) >= 2 )
                  {
                    uint24be = ngtcp2_get_uint16be(&v23, (unsigned __int16 *)((char *)v11 + v12));
                    ngtcp2_buf_trunc((__int64)v25, v23);
                    while ( (unsigned __int64)((char *)v27 - (char *)uint24be) >= 4 )
                    {
                      v13 = ngtcp2_get_uint16be(&v21, uint24be);
                      uint24be = v13;
                      if ( !v21 )
                      {
                        uint24be = ngtcp2_get_uint16be(&v23, v13);
                        if ( v23 >= 2uLL && (char *)v27 - (char *)uint24be >= (unsigned __int64)v23 )
                        {
                          ngtcp2_buf_trunc((__int64)v25, v23);
                          v16 = ngtcp2_get_uint16be(&v23, uint24be);
                          result = 0;
                          uint24be = v16;
                          if ( v23 < 3uLL || (char *)v27 - (char *)v16 < (unsigned __int64)v23 )
                            return result;
                          ngtcp2_buf_trunc((__int64)v25, v23);
                          v17 = uint24be;
                          v18 = (unsigned __int16 *)((char *)uint24be + 1);
                          uint24be = (unsigned __int16 *)((char *)uint24be + 1);
                          if ( !*(_BYTE *)v17 )
                          {
                            v19 = ngtcp2_get_uint16be(&v23, v18);
                            v20 = (unsigned __int16 *)v23;
                            if ( (char *)v27 - (char *)v19 >= (unsigned __int64)v23 )
                            {
                              *a1 = v19;
                              a1[1] = v20;
                              return 1;
                            }
                          }
                        }
                        return 0;
                      }
                      v14 = sub_100490A48(v25);
                      result = 0;
                      if ( v14 )
                        return result;
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  return 0;
}
