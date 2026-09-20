// -[DLWHTTP2UpstreamConnection writeFrameAsHTTP1Request:] @ 0x1000fc1c0
void __cdecl -[DLWHTTP2UpstreamConnection writeFrameAsHTTP1Request:](DLWHTTP2UpstreamConnection *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2H1Simulator *v5; // x20

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "type") == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    -[DLWHTTP2H1Simulator sendRequest:](v5, "sendRequest:", v4);
LABEL_5:
    objc_release(v5);
    goto LABEL_6;
  }
  if ( !(unsigned int)objc_msgSend(v4, "type") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    -[DLWHTTP2H1Simulator sendDataFrame:](v5, "sendDataFrame:", v4);
    goto LABEL_5;
  }
LABEL_6:
  objc_release(v4);
}
