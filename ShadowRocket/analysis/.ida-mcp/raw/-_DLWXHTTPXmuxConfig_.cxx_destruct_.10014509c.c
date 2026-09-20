// -[DLWXHTTPXmuxConfig .cxx_destruct] @ 0x10014509c
void __cdecl -[DLWXHTTPXmuxConfig .cxx_destruct](DLWXHTTPXmuxConfig *self, SEL a2)
{
  objc_storeStrong((id *)&self->_hMaxReusableSecs, 0);
  objc_storeStrong((id *)&self->_hMaxRequestTimes, 0);
  objc_storeStrong((id *)&self->_cMaxReuseTimes, 0);
  objc_storeStrong((id *)&self->_maxConnections, 0);
  objc_storeStrong((id *)&self->_maxConcurrency, 0);
}
