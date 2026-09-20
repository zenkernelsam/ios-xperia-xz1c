// -[DLWHTTP2MitmSession notifyProcessData] @ 0x1000f38fc size=0x58
void __cdecl -[DLWHTTP2MitmSession notifyProcessData](DLWHTTP2MitmSession *self, SEL a2)
{
  DLWHTTP2MitmSessionDelegate *v3; // x0
  DLWHTTP2MitmSessionDelegate *v4; // x20

  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
    v4 = v3;
    if ( v3 )
      -[DLWHTTP2MitmSessionDelegate mitmSessionDidProcessData:](v3, "mitmSessionDidProcessData:", self);
    objc_release(v4);
  }
}