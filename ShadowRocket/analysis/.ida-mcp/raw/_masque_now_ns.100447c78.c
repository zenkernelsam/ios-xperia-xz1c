// _masque_now_ns @ 0x100447c78
__int64 masque_now_ns()
{
  timespec v1; // [xsp+0h] [xbp-10h] BYREF

  clock_gettime(_CLOCK_MONOTONIC, &v1);
  return v1.tv_nsec + 1000000000 * v1.tv_sec;
}
