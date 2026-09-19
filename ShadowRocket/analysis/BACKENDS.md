# 协议后端方法矩阵（自 raw 语料生成）

## DLWAnyTLSBackend  (10)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendReadNextDatagram_
- backendWriteData__
- dealloc_
- packetParser_
- setPacketParser__

## DLWBackend  (50)
- .cxx_destruct_
- ALPN_
- backendHasFailed_
- backendNextReadLength_
- canSwitchToHTTP2_
- chain_
- dataSource_
- delegate_
- endpoint_
- fallback_
- finalHost_
- finalPort_
- flags_
- host_
- httpRequstWrapLengthWithHost__
- httpRequstWrap__
- httpRequstWrap_host__
- httpResponseParse__
- httpResponseParse_length_processed__
- initWithServer_delegate__
- init_
- isConnect_
- isDatagram_
- pendingProxyDataLengthForWrite_
- policyFeedback_
- port_
- quicMatched_
- server_
- setChain__
- setDelegate__
- setEndpoint__
- setFlags__
- setHost__
- setIsConnect__
- setIsDatagram__
- setPolicyFeedback__
- setPort__
- setQuicMatched__
- setServer__
- setShouldCloseGracefully__
- setSwitchingProtocols__
- setTlsWrap__
- shouldCloseGracefully_
- sslContextWithSettings__
- success_
- switchingProtocols_
- tlsWrap_
- usesUDPTransport_
- writeProxyWithBytes_length__
- writeProxyWithData_startWriting__

## DLWBrookBackend  (8)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendNextReadLength_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- dealloc_

## DLWChainBackend  (31)
- .cxx_destruct_
- ALPN_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendNextReadLength_
- backendPreTlsSettings_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- backend_
- dealloc_
- finalHost_
- finalPort_
- forward_
- hasNextChain_
- initWithNextTLSWrapBackend__
- initWithPreTLSWrapBackend__
- initWithServer_forward_delegate__
- initWithServer_forward_delegate_depth__
- initWithTLSServer_forward_delegate__
- initWithTLSServer_forward_delegate_depth__
- isDatagram_
- isPreTLSBackendRequired_
- pendingProxyDataLengthForWrite_
- setBackend__
- setDelegate__
- setForward__
- setIsDatagram__
- takeProxyDataWithBytes_length__
- writeProxyWithData_startWriting__

## DLWGFWPressBackend  (19)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- dealloc_
- doHTTPHandshake__
- parseBodyBuffer__
- parseBuffer__
- parseHeaderBuffer__
- parseIVBuffer__
- parseNoiseBuffer__
- reading_
- setReading__
- setWaitingData__
- storeBuffer__
- waitingData_

## DLWGostBackend  (13)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendParseData__
- backendReadData_state__
- backendReadNextDatagram_
- backendTlsSettings_
- backendWriteData__
- chunkLength_
- dealloc_
- setChunkLength__
- setState__
- state_

## DLWHTTP2Backend  (8)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendWriteData__
- dealloc_
- handshaked_
- setHandshaked__

## DLWHTTPBackend  (9)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- backendWritePlainData__
- dealloc_
- generatePaddingString_

## DLWHysteria2Backend  (6)
- .cxx_destruct_
- addressData_
- backendHandshake_
- backendReadData_state__
- backendWriteData__
- setAddressData__

## DLWHysteriaBackend  (8)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendReadData_state__
- backendWriteData__
- frags_
- initWithServer_delegate__
- setFrags__

## DLWLuaBackend  (16)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendExecuteMethod_context_data_code__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendSupportsWithContext__
- backendTlsSettings_
- backendWriteData__
- counter_
- data_
- dealloc_
- setCounter__
- setData__
- setUid__
- uid_

## DLWMasqueBackend  (2)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_

## DLWMieruBackend  (21)
- .cxx_destruct_
- atyp_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendReadData_state__
- backendReadNextDatagram_
- backendWriteData__
- buffer_
- pendingLength_
- repCode_
- requestSent_
- responseReceived_
- setAtyp__
- setBuffer__
- setPendingLength__
- setRepCode__
- setRequestSent__
- setResponseReceived__
- setState__
- state_
- wrapDatagram__

## DLWOpenConnectBackend  (2)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_

## DLWSSBackend  (14)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendNextReadLength_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- backend_
- dealloc_
- handshakeBuffer__
- setBackend__
- setDelegate__
- shouldCloseGracefully_

## DLWSSHBackend  (11)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendReadData_state__
- backendReadNextDatagram_
- backendWriteData__
- buildDNSData_
- initWithServer_delegate__
- packetParser_
- parseDnsResponse_length__
- setPacketParser__

## DLWSSRBackend  (8)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- dealloc_
- encryptBuffer__

## DLWSnellBackend  (23)
- appendUDPAddressToBuffer__
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendNextReadLength_
- backendReadData_state__
- backendReadNextDatagram_
- backendTlsSettings_
- backendWriteData__
- backendWriteFinal_
- connectCommand_
- dataFromUDPBuffer__
- dealloc_
- handshakeBuffer__
- isMux_
- receivedFinal_
- resetFinal_
- setMux__
- setReceivedFinal__
- usesQUICProxy_
- usesSessionCrypto_
- usesUDPTransport_
- v6Mode_

## DLWSocksBackend  (21)
- addressLength_
- addressType_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendTlsSettings_
- backendWriteData__
- dealloc_
- parseBuffer_length_state__
- setAddressLength__
- setAddressType__
- setState__
- socksChapAuth_
- socksChapFree_
- socksChapHmacMD5_
- socksConnect_
- socksOpen_
- socksPacketWithData__
- socksUserPassAuth_
- state_

## DLWSudokuBackend  (53)
- .cxx_destruct_
- appendHTTPTransportData__
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendReadNextDatagram_
- backendWriteData__
- cachedTargetAddress_
- clearClient_
- config_
- consumeHTTPResponseHeaderAppendingTo_state__
- dealloc_
- decodeWebSocketFramesAppendingTo_state__
- effectiveMode_
- encodedTargetAddress_
- httpMaskAuthTokenForMode_method_path__
- httpPayloadIncoming_
- httpRequestSent_
- httpResponseIncoming_
- httpTransportReady_
- legacyHTTPMaskHeader_
- markFailed_
- mode_
- parseUoTBytes__
- resetConnectionState_
- sendClientHello_
- sendNativeMuxTarget_
- sendSessionIntent_
- sendWebSocketUpgradeRequest_
- setCachedTargetAddress__
- setConfig__
- setHttpPayloadIncoming__
- setHttpRequestSent__
- setHttpResponseIncoming__
- setHttpTransportReady__
- setMode__
- setSudokuState__
- setUotIncoming__
- setUotPacketIndex__
- setUotPackets__
- setWebSocketKey__
- setupClient_
- stringFromSudokuBuffer__
- sudokuState_
- unwrapHTTPData_state__
- uotIncoming_
- uotPacketIndex_
- uotPackets_
- usesMuxAdapter_
- webSocketKey_
- webSocketRequestWithEarlyData__
- wrapHTTPPayload__

## DLWTLSBackend  (21)
- .cxx_destruct_
- ALPN_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendNextReadLength_
- backendReadData_state__
- backendWriteData__
- closeTLS_
- dealloc_
- drainWriteBIO_
- earlyData_
- handshaked_
- parseTLSRecord__
- pendingProxyDataLengthForWrite_
- setEarlyData__
- setHandshaked__
- startTLS__
- takeProxyDataWithBytes_length__
- tlsWriteData__
- writeEarlyData_

## DLWTUICBackend  (21)
- .cxx_destruct_
- appendAddressToBuffer__
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendReadData_state__
- backendWriteData__
- handshaked_
- isJuicity_
- messageLength_
- message_
- parseJuicityDatagram__
- payloads_
- pending_
- setHandshaked__
- setIsJuicity__
- setMessageLength__
- setMessage__
- setPayloads__
- setPending__
- setState__
- state_

## DLWTrojanBackend  (17)
- .cxx_destruct_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendReadNextDatagram_
- backendTlsSettings_
- backendWriteData__
- backend_
- dealloc_
- generateAuthData_
- generateMuxData_
- remainLength_
- setBackend__
- setDelegate__
- setRemainLength__
- shouldCloseGracefully_

## DLWTrustTunnelBackend  (2)
- dealloc_
- initWithServer_delegate__

## DLWUoTBackend  (12)
- .cxx_destruct_
- backendReadNextDatagram_
- forwardBuffer_payload__
- isTrustTunnel_
- isUoTRequest_
- isUoTVersion2_
- packetParser_
- parseWithBytes_length__
- setIsTrustTunnel__
- setIsUoTRequest__
- setIsUoTVersion2__
- setPacketParser__

## DLWVmessBackend  (41)
- .cxx_destruct_
- appendStreamBuffer_toData__
- appendStreamBuffer_toData_toBuffer__
- backendConnectWithHost_onPort_isConnect__
- backendEncodePacketWithBuffer_data__
- backendHandshake_
- backendHasFailed_
- backendNextReadLength_
- backendParseData__
- backendReadData_state__
- backendReadNextDatagram_
- backendTlsSettings_
- backendWriteData__
- backendWriteRequest_
- backendWriteVlessData__
- backendWriteVmessData__
- backendXUDPPacketWithBuffer_data__
- backend_
- consumeStreamBuffer_kind__
- dealloc_
- discardLength_
- drainStreamOutput__
- drainStreamOutput_toData__
- drainStreamOutput_toData_toBuffer__
- earlyDataToStringWithMaxLength__
- flushCiphertext_
- packetParser_
- setBackend__
- setDelegate__
- setDiscardLength__
- setPacketParser__
- shouldCloseGracefully_
- shouldTransformRead_
- shouldTransformWrite_
- transformBytes_length_operation_appendToData_appendToBuffer__
- vlessStreamFree_
- vlessStreamHandshake_
- vlessStreamInit_
- vlessStreamTransformBuffer_operation__
- vlessStreamTransformBytes_length_operation__
- writeCiphertext__

## DLWWSBackend  (34)
- asPlugin_
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_
- backendHasFailed_
- backendReadData_state__
- backendTlsSettings_
- backendWriteBytes_length__
- backendWriteData__
- closed_
- commonInit_
- errored_
- headerReceived_
- headerSent_
- initWithBackend_runAsPlugin__
- initWithBackend_usingTLS__
- initWithServer_delegate__
- initWithServer_delegate_usingTLS__
- init_
- setAsPlugin__
- setClosed__
- setErrored__
- setHeaderReceived__
- setHeaderSent__
- setUsingTLS__
- usingTLS_
- websocketBinaryFrame__
- websocketClose_
- websocketNextReadLength_
- websocketParse__
- websocketPing_
- websocketPong_
- websocketWriteHandshakeWithString__
- websocketWriteHandshake_
- websocketWriteMessageType_code__

## DLWWireGuardBackend  (2)
- backendConnectWithHost_onPort_isConnect__
- backendHandshake_

