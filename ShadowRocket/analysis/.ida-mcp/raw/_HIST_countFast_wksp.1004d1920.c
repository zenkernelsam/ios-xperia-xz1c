// _HIST_countFast_wksp @ 0x1004d1920
__int64 __fastcall HIST_countFast_wksp(
        unsigned int *a1,
        unsigned int *a2,
        unsigned __int8 *a3,
        unsigned __int64 a4,
        void *a5,
        unsigned __int64 a6)
{
  if ( a4 <= 0x5DB )
    return (unsigned int)HIST_count_simple(a1, a2, a3, a4);
  if ( ((unsigned __int8)a5 & 3) != 0 )
    return -1;
  if ( a6 >= 0x1000 )
    return sub_1004D1970(a1, (int)a2, (int)a3, a4, 0, a5);
  return -66;
}
