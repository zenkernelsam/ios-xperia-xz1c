// _HIST_count_wksp @ 0x1004d1bf0
__int64 __fastcall HIST_count_wksp(
        void *a1,
        unsigned int *a2,
        unsigned __int8 *a3,
        unsigned __int64 a4,
        void *a5,
        unsigned __int64 a6)
{
  if ( ((unsigned __int8)a5 & 3) != 0 )
    return -1;
  if ( a6 < 0x1000 )
    return -66;
  if ( *a2 <= 0xFE )
    return sub_1004D1970(a1, (int)a2, (int)a3, a4, 1, a5);
  *a2 = 255;
  return HIST_countFast_wksp((unsigned int *)a1, a2, a3, a4, a5, a6);
}
