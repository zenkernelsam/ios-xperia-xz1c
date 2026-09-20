// -[DLWXHTTP2Socket isH2HealthyForReuse] @ 0x1000bf220
bool __cdecl -[DLWXHTTP2Socket isH2HealthyForReuse](DLWXHTTP2Socket *self, SEL a2)
{
  double Current; // d8
  double v5; // d0

  if ( -[DLWXHTTPSocket closed](self, "closed") )
    return 0;
  if ( !-[DLWXHTTP2Socket h2Ready](self, "h2Ready") )
    return 1;
  if ( !self->h2session || -[DLWXHTTP2Socket pingOutstanding](self, "pingOutstanding") )
    return 0;
  Current = CFAbsoluteTimeGetCurrent();
  -[DLWXHTTP2Socket lastIngressActive](self, "lastIngressActive");
  return Current - v5 < 24.0;
}
