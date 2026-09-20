// -[DLWHTTP2MitmSession shouldBufferResponseFramesForContext:] @ 0x1000f1584 size=0x54
bool __cdecl -[DLWHTTP2MitmSession shouldBufferResponseFramesForContext:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  unsigned __int8 v5; // w20

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3 && ((unsigned int)objc_msgSend(v3, "responseEndStream") & 1) == 0 )
    v5 = (unsigned __int8)objc_msgSend(v4, "bufferingResponseFrames");
  else
    v5 = 0;
  objc_release(v4);
  return v5;
}