// -[DLWAmneziaWGObfuscator randomTrailerSizeForPacketSize:udpWindow:] @ 0x1001532fc
unsigned int __cdecl -[DLWAmneziaWGObfuscator randomTrailerSizeForPacketSize:udpWindow:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        unsigned __int64 a3,
        unsigned int a4)
{
  if ( a4 > a3 && self->v3Config.random_trailers )
    return arc4random_uniform(a4 - a3);
  else
    return 0;
}
