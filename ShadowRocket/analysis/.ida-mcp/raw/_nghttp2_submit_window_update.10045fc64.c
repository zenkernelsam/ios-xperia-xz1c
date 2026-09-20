// _nghttp2_submit_window_update @ 0x10045fc64
__int64 __fastcall nghttp2_submit_window_update(int *a1, __int64 a2, __int64 a3, unsigned int a4)
{
  __int64 result; // x0
  int *v7; // x21
  __int64 v8; // x3
  _DWORD *v9; // x8
  unsigned int v10; // [xsp+Ch] [xbp-24h] BYREF

  v10 = a4;
  if ( !a4 )
    return 0;
  if ( !(_DWORD)a3 )
  {
    result = nghttp2_adjust_local_window_size(a1 + 663, a1 + 660, a1 + 662, (int *)&v10);
    if ( (_DWORD)result )
      return result;
    v8 = v10;
    if ( (int)v10 > 0 )
    {
      v9 = a1 + 661;
      goto LABEL_10;
    }
    return 0;
  }
  result = nghttp2_session_get_stream((__int64)a1, a3);
  if ( result )
  {
    v7 = (int *)result;
    result = nghttp2_adjust_local_window_size((int *)(result + 100), v7 + 22, v7 + 24, (int *)&v10);
    if ( !(_DWORD)result )
    {
      v8 = v10;
      if ( (int)v10 > 0 )
      {
        v9 = v7 + 23;
LABEL_10:
        *v9 = (*v9 - v8) & ~((*v9 - (int)v8) >> 31);
        return nghttp2_session_add_window_update((__int64)a1, 0, a3, v8);
      }
      return 0;
    }
  }
  return result;
}
