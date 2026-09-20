// -[DLWHTTP2Session setPingTimer:] @ 0x1000ffd60 size=0x14
void __cdecl -[DLWHTTP2Session setPingTimer:](DLWHTTP2Session *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pingTimer, a3);
}