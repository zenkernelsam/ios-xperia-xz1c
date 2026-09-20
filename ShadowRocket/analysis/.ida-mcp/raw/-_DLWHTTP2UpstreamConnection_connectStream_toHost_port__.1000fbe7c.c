// -[DLWHTTP2UpstreamConnection connectStream:toHost:port:] @ 0x1000fbe7c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2UpstreamConnection connectStream:toHost:port:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        int a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x19
  __int64 v6; // x20
  id v8; // x22
  DLWHTTP2H1Simulator *v9; // x21

  v5 = a5;
  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
  -[DLWHTTP2H1Simulator connectStream:toHost:port:](v9, "connectStream:toHost:port:", v6, v8, v5);
  objc_release(v8);
  objc_release(v9);
}
