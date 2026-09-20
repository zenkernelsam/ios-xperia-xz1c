// -[DLWHTTP2MitmSession coordinator:didFailWithError:] @ 0x1000f4ce4 size=0x98
void __cdecl -[DLWHTTP2MitmSession coordinator:didFailWithError:](DLWHTTP2MitmSession *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWHTTP2MitmSessionDelegate *v6; // x0
  DLWHTTP2MitmSessionDelegate *v7; // x21

  v5 = objc_retain(a4);
  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    -[DLWHTTP2MitmSession setIsUpstreamConnecting:](self, "setIsUpstreamConnecting:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
    v7 = v6;
    if ( v6 && (objc_opt_respondsToSelector(v6, "mitmSession:didCloseWithError:") & 1) != 0 )
      -[DLWHTTP2MitmSessionDelegate mitmSession:didCloseWithError:](v7, "mitmSession:didCloseWithError:", self, v5);
    -[DLWHTTP2MitmSession close](self, "close");
    objc_release(v7);
  }
  objc_release(v5);
}