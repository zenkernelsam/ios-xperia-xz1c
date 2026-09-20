// -[DLWHTTP2MitmSession codec:didReceiveFrame:] @ 0x1000f1d40 size=0x7c
void __cdecl -[DLWHTTP2MitmSession codec:didReceiveFrame:](DLWHTTP2MitmSession *self, SEL a2, id a3, id a4)
{
  id v5; // x19

  v5 = objc_retain(a4);
  if ( (unsigned int)objc_msgSend(v5, "type") == 1 )
  {
    if ( (unsigned int)objc_msgSend(v5, "isTrailer") )
      -[DLWHTTP2MitmSession handleClientTrailerFrame:](self, "handleClientTrailerFrame:", v5);
    else
      -[DLWHTTP2MitmSession handleHeadersFrame:](self, "handleHeadersFrame:", v5);
  }
  else if ( !(unsigned int)objc_msgSend(v5, "type") )
  {
    -[DLWHTTP2MitmSession handleDataFrame:](self, "handleDataFrame:", v5);
  }
  objc_release(v5);
}