// -[DLWHTTP2MitmSession canSendDataToClientNow] @ 0x1000f0f68 size=0x48
bool __cdecl -[DLWHTTP2MitmSession canSendDataToClientNow](DLWHTTP2MitmSession *self, SEL a2)
{
  DLWHTTP2MitmSession *v2; // x19
  DLWHTTP2MitmSessionDelegate *v3; // x20

  v2 = self;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
  LOBYTE(v2) = -[DLWHTTP2MitmSession canSendDataToClientNowWithDelegate:](v2, "canSendDataToClientNowWithDelegate:", v3);
  objc_release(v3);
  return (char)v2;
}