// -[DLWHTTP2H1ConnectionWrapper connect] @ 0x1000edd40
bool __cdecl -[DLWHTTP2H1ConnectionWrapper connect](DLWHTTP2H1ConnectionWrapper *self, SEL a2)
{
  DLWHTTP2H1ConnectionWrapper *v2; // x19
  NSString *v3; // x20

  v2 = self;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase host](self, "host"));
  LOBYTE(v2) = -[DLWHTTP2UpstreamBase connectToHost:port:error:](
                 v2,
                 "connectToHost:port:error:",
                 v3,
                 -[DLWHTTP2UpstreamBase port](v2, "port"),
                 0);
  objc_release(v3);
  return (char)v2;
}
