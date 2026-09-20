// -[DLWTailscaleSocket sendRegisterRequest] @ 0x100134628
void __cdecl -[DLWTailscaleSocket sendRegisterRequest](DLWTailscaleSocket *self, SEL a2)
{
  id v3; // x20

  if ( !self->_registerSent )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket buildRegisterRequestBody](self, "buildRegisterRequestBody"));
    if ( v3 )
    {
      -[DLWTailscaleSocket submitHTTP2RequestWithPath:bodyData:stream:includeLBHeader:](
        self,
        "submitHTTP2RequestWithPath:bodyData:stream:includeLBHeader:",
        "/machine/register",
        v3,
        &self->_registerStream,
        1);
      self->_registerSent = 1;
    }
    else
    {
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("register request build failed"));
    }
    objc_release(v3);
  }
}
