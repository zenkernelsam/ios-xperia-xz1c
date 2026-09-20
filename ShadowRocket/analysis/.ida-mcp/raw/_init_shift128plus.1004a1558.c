// _init_shift128plus @ 0x1004a1558
void init_shift128plus()
{
  time_t v0; // x0

  if ( (byte_100804CB0 & 1) == 0 )
  {
    byte_100804CB0 = 1;
    v0 = time(0);
    qword_100800FF8 = (unsigned __int64)&_mh_execute_header & 0xFFFFFFFF00000000LL | (unsigned int)v0;
    qword_100801000 = (v0 << 32) | 1;
  }
}
