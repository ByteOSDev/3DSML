#include "http_client.hpp"
#include "network.hpp"
#include <curl/curl.h>
#include <3ds.h>
#include <cstdio>
#include <cstring>
namespace {
constexpr const char* CA_BUNDLE_PATH = "sdmc:/config/ssl/cacert.pem";
struct Transfer { CURL* curl=nullptr; HttpClient::DataCallback callback=nullptr; void* user=nullptr; HttpClient::ProgressCallback progress=nullptr; void* progressUser=nullptr; unsigned long maximum=0; unsigned long received=0; bool aborted=false; };
int ProgressData(void* opaque, curl_off_t totalDownload, curl_off_t downloaded, curl_off_t, curl_off_t) {
 Transfer* t=static_cast<Transfer*>(opaque); if(!t || !t->progress) return 0;
 const unsigned long long total=totalDownload>0?static_cast<unsigned long long>(totalDownload):0ULL;
 const unsigned long long current=downloaded>0?static_cast<unsigned long long>(downloaded):t->received;
 if(!t->progress(t->progressUser,current,total)) { t->aborted=true; return 1; } return 0;
}
size_t WriteData(char* data,size_t size,size_t count,void* opaque) {
 Transfer* t=static_cast<Transfer*>(opaque); const size_t bytes=size*count; long status=0;
 if(!bytes) return 0;
 curl_easy_getinfo(t->curl,CURLINFO_RESPONSE_CODE,&status);
 if(status!=200) return bytes;
 if(bytes>t->maximum || t->received>t->maximum-bytes) { t->aborted=true; return 0; }
 if(t->callback && !t->callback(t->user,reinterpret_cast<const u8*>(data),bytes)) { t->aborted=true; return 0; }
 t->received+=static_cast<unsigned long>(bytes); return bytes;
}
bool EnsureCurl() {
 static bool initialized=false; if(initialized) return true; if(!Network::AcquireSockets()) return false;
 if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK) { Network::ReleaseSockets(); return false; }
 initialized=true; return true;
}
}
namespace HttpClient {
bool Get(const char* url,const char* agent,unsigned long maxBytes,DataCallback cb,void* user,Diagnostics* diagnostics,ProgressCallback progress,void* progressUser) {
 Diagnostics local={}; Diagnostics& info=diagnostics?*diagnostics:local; info={};
 if(!url || std::strncmp(url,"https://",8)!=0) { std::snprintf(info.error,sizeof(info.error),"Only HTTPS URLs are allowed"); return false; }
 FILE* ca=std::fopen(CA_BUNDLE_PATH,"rb"); if(!ca) { std::snprintf(info.error,sizeof(info.error),"Luma CA bundle missing: %s",CA_BUNDLE_PATH); return false; } std::fclose(ca);
 if(!EnsureCurl()) { std::snprintf(info.error,sizeof(info.error),"SOC/libcurl initialization failed"); return false; }
 CURL* curl=curl_easy_init(); if(!curl) { std::snprintf(info.error,sizeof(info.error),"curl_easy_init failed"); return false; }
 Transfer t={}; t.curl=curl; t.callback=cb; t.user=user; t.progress=progress; t.progressUser=progressUser; t.maximum=maxBytes; char errorBuffer[CURL_ERROR_SIZE]={};
 curl_easy_setopt(curl,CURLOPT_URL,url); curl_easy_setopt(curl,CURLOPT_USERAGENT,agent?agent:"3DSML");
 curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,1L); curl_easy_setopt(curl,CURLOPT_MAXREDIRS,5L);
 curl_easy_setopt(curl,CURLOPT_PROTOCOLS_STR,"https"); curl_easy_setopt(curl,CURLOPT_REDIR_PROTOCOLS_STR,"https");
 curl_easy_setopt(curl,CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2); curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
 curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L); curl_easy_setopt(curl,CURLOPT_CAINFO,CA_BUNDLE_PATH);
 curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,20L); curl_easy_setopt(curl,CURLOPT_TIMEOUT,900L);
 curl_easy_setopt(curl,CURLOPT_IPRESOLVE,CURL_IPRESOLVE_V4); curl_easy_setopt(curl,CURLOPT_DNS_CACHE_TIMEOUT,0L);
 curl_easy_setopt(curl,CURLOPT_LOW_SPEED_LIMIT,1L); curl_easy_setopt(curl,CURLOPT_LOW_SPEED_TIME,90L);
 curl_easy_setopt(curl,CURLOPT_ACCEPT_ENCODING,"");
 if(progress) { curl_easy_setopt(curl,CURLOPT_NOPROGRESS,0L); curl_easy_setopt(curl,CURLOPT_XFERINFOFUNCTION,ProgressData); curl_easy_setopt(curl,CURLOPT_XFERINFODATA,&t); }
 // A larger receive buffer reduces callback and SD-write overhead on 3DS Wi-Fi.
 curl_easy_setopt(curl,CURLOPT_BUFFERSIZE,65536L); curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
 curl_easy_setopt(curl,CURLOPT_ERRORBUFFER,errorBuffer); curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,WriteData); curl_easy_setopt(curl,CURLOPT_WRITEDATA,&t);
 CURLcode code=CURLE_OK;
 for(int attempt=0;attempt<3;++attempt) {
  errorBuffer[0]='\0';
  code=curl_easy_perform(curl);
  if(code!=CURLE_COULDNT_RESOLVE_HOST && code!=CURLE_COULDNT_RESOLVE_PROXY) break;
  if(attempt<2) svcSleepThread(500000000LL);
 }
 info.curlCode=(int)code; info.downloaded=t.received; info.callbackAborted=t.aborted;
 curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&info.httpStatus); curl_easy_getinfo(curl,CURLINFO_SSL_VERIFYRESULT,&info.tlsVerifyResult);
 curl_easy_getinfo(curl,CURLINFO_REDIRECT_COUNT,&info.redirectCount); curl_off_t contentLength=-1; curl_easy_getinfo(curl,CURLINFO_CONTENT_LENGTH_DOWNLOAD_T,&contentLength); info.contentLength=static_cast<long long>(contentLength);
 char* effective=nullptr; if(curl_easy_getinfo(curl,CURLINFO_EFFECTIVE_URL,&effective)==CURLE_OK && effective) std::snprintf(info.effectiveUrl,sizeof(info.effectiveUrl),"%s",effective);
 if(errorBuffer[0]) std::snprintf(info.error,sizeof(info.error),"%s",errorBuffer);
 else if(t.aborted) std::snprintf(info.error,sizeof(info.error),"Response exceeded limit or callback failed");
 else if(code==CURLE_COULDNT_RESOLVE_HOST || code==CURLE_COULDNT_RESOLVE_PROXY) std::snprintf(info.error,sizeof(info.error),"DNS lookup failed after 3 attempts; check Wi-Fi connection and console DNS settings");
 else if(code!=CURLE_OK) std::snprintf(info.error,sizeof(info.error),"%s",curl_easy_strerror(code));
 curl_easy_cleanup(curl); return code==CURLE_OK && info.httpStatus==200 && !t.aborted && t.received>0;
}
void FormatError(char* out,std::size_t cap,const Diagnostics& d,bool extensive) {
 if(!out || !cap) return;
 // Common transport failures usually mean Wi-Fi is disabled/disconnected,
 // DNS is unavailable, or the connected network has no internet access.
 // Keep these messages actionable instead of exposing curl diagnostics.
 const bool connectivityFailure =
  d.curlCode==CURLE_COULDNT_RESOLVE_HOST ||
  d.curlCode==CURLE_COULDNT_RESOLVE_PROXY ||
  d.curlCode==CURLE_COULDNT_CONNECT ||
  d.curlCode==CURLE_OPERATION_TIMEDOUT ||
  d.curlCode==CURLE_SEND_ERROR ||
  d.curlCode==CURLE_RECV_ERROR ||
  d.curlCode==CURLE_GOT_NOTHING ||
  d.curlCode==CURLE_INTERFACE_FAILED ||
  d.curlCode==CURLE_AGAIN ||
  (d.curlCode==0 && d.error[0] &&
   std::strstr(d.error,"SOC/libcurl initialization failed")!=nullptr);
 if(!extensive && !d.httpStatus && connectivityFailure) {
  std::snprintf(out,cap,"No internet connection. Turn Wi-Fi on and connect to a network with internet access, then try again.");
  return;
 }
 if(!extensive) {
  if(d.httpStatus && d.curlCode==0)
   std::snprintf(out,cap,"HTTPS server returned HTTP %ld",d.httpStatus);
  else if(d.error[0])
   std::snprintf(out,cap,"HTTPS request failed: %.100s",d.error);
  else
   std::snprintf(out,cap,"HTTPS request failed (curl %d)",d.curlCode);
  return;
 }
 std::snprintf(out,cap,"CURL=%d HTTP=%ld TLS_VERIFY=%ld REDIRECTS=%ld\nBYTES=%lu CONTENT_LENGTH=%lld ABORTED=%u\nERROR=%.150s\nURL=%.240s",d.curlCode,d.httpStatus,d.tlsVerifyResult,d.redirectCount,d.downloaded,d.contentLength,d.callbackAborted?1u:0u,d.error[0]?d.error:"(none)",d.effectiveUrl[0]?d.effectiveUrl:"(unavailable)");
}
}
