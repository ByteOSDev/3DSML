#include "music_metadata.hpp"
#include "m4a_adapter.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <sys/stat.h>

namespace
{
    static const unsigned char pngSignature[8] = {137,80,78,71,13,10,26,10};

    void Copy(char* out, size_t capacity, const char* value, size_t length)
    {
        if (!out || !capacity || !value || !length) return;
        if (length >= capacity) length = capacity - 1;
        std::memcpy(out, value, length);
        out[length] = 0;
        while (length && (static_cast<unsigned char>(out[length - 1]) < 32 ||
            out[length - 1] == ' ')) out[--length] = 0;
    }

    bool Ext(const char* path, const char* extension)
    {
        const char* dot = std::strrchr(path ? path : "", '.');
        if (!dot) return false;
        for (size_t i = 0; dot[i] && extension[i]; ++i)
        {
            char a = dot[i], b = extension[i];
            if (a >= 'A' && a <= 'Z') a = static_cast<char>(a + 32);
            if (b >= 'A' && b <= 'Z') b = static_cast<char>(b + 32);
            if (a != b) return false;
            if (!dot[i + 1] || !extension[i + 1]) return dot[i + 1] == extension[i + 1];
        }
        return false;
    }

    unsigned Be32(const unsigned char* p)
    {
        return (static_cast<unsigned>(p[0]) << 24) |
            (static_cast<unsigned>(p[1]) << 16) |
            (static_cast<unsigned>(p[2]) << 8) | p[3];
    }

    unsigned Le32(const unsigned char* p)
    {
        return static_cast<unsigned>(p[0]) |
            (static_cast<unsigned>(p[1]) << 8) |
            (static_cast<unsigned>(p[2]) << 16) |
            (static_cast<unsigned>(p[3]) << 24);
    }

    void TextValue(char* out, size_t cap, const unsigned char* data, size_t size)
    {
        if (!size) return;
        const unsigned encoding = data[0];
        const unsigned char* p = data + 1;
        size_t n = size - 1;
        if (encoding == 0 || encoding == 3)
        {
            while (n && *p == 0) { ++p; --n; }
            Copy(out, cap, reinterpret_cast<const char*>(p), n);
        }
        else
        {
            // ID3 UTF-16: retain ASCII code points and replace unsupported
            // code points with '?', while respecting byte order and BOM.
            bool little = false;
            if (n >= 2 && p[0] == 0xFF && p[1] == 0xFE) { little = true; p += 2; n -= 2; }
            else if (n >= 2 && p[0] == 0xFE && p[1] == 0xFF) { p += 2; n -= 2; }
            size_t w = 0;
            for (size_t i = 0; i + 1 < n && w + 1 < cap; i += 2)
            {
                const unsigned code = little ? (p[i] | (p[i + 1] << 8)) :
                    ((p[i] << 8) | p[i + 1]);
                if (!code) break;
                out[w++] = code < 128 ? static_cast<char>(code) : '?';
            }
            out[w] = 0;
        }
    }

    void SetFrame(MusicMetadata::Track* m, const char* id,
        const unsigned char* data, unsigned size)
    {
        if (!m || !size) return;
        if (!std::strcmp(id,"TIT2")) TextValue(m->title,sizeof(m->title),data,size);
        else if (!std::strcmp(id,"TPE1")) TextValue(m->artist,sizeof(m->artist),data,size);
        else if (!std::strcmp(id,"TALB")) TextValue(m->album,sizeof(m->album),data,size);
        else if (!std::strcmp(id,"TPE2")) TextValue(m->albumArtist,sizeof(m->albumArtist),data,size);
        else if (!std::strcmp(id,"TCON")) TextValue(m->genre,sizeof(m->genre),data,size);
        else if (!std::strcmp(id,"TDRC") || !std::strcmp(id,"TYER"))
            TextValue(m->year,sizeof(m->year),data,size);
        else if (!std::strcmp(id,"TRCK")) TextValue(m->track,sizeof(m->track),data,size);
        else if (!std::strcmp(id,"TPOS")) TextValue(m->disc,sizeof(m->disc),data,size);
        else if (!std::strcmp(id,"TCOM")) TextValue(m->composer,sizeof(m->composer),data,size);
        else if (!std::strcmp(id,"TLEN")) TextValue(m->duration,sizeof(m->duration),data,size);
        else if (!std::strcmp(id,"COMM") && size > 5)
        {
            const unsigned encoding = data[0];
            size_t offset = 4;
            if (encoding == 0 || encoding == 3)
            {
                while (offset < size && data[offset]) ++offset;
                if (offset < size) ++offset;
            }
            else
            {
                while (offset + 1 < size && (data[offset] || data[offset + 1])) offset += 2;
                if (offset + 1 < size) offset += 2;
            }
            if (offset < size)
            {
                unsigned char text[256] = {};
                const size_t copy = size - offset < sizeof(text) - 1 ?
                    size - offset : sizeof(text) - 1;
                text[0] = static_cast<unsigned char>(encoding);
                std::memcpy(text + 1, data + offset, copy);
                TextValue(m->comment, sizeof(m->comment), text, copy + 1);
            }
        }
    }

    void ParseId3(const unsigned char* bytes, size_t length, MusicMetadata::Track* m)
    {
        if (length < 10 || std::memcmp(bytes,"ID3",3)) return;
        const unsigned version = bytes[3];
        if (version < 2 || version > 4) return;
        const unsigned tagSize = (bytes[6] & 127u) << 21 |
            (bytes[7] & 127u) << 14 | (bytes[8] & 127u) << 7 | (bytes[9] & 127u);
        if (tagSize > length - 10) return;
        size_t pos = 10, end = 10 + tagSize;
        while (pos + (version == 2 ? 6u : 10u) <= end)
        {
            const unsigned char* f = bytes + pos;
            if (!f[0]) break;
            char id[5] = {};
            const unsigned idLength = version == 2 ? 3 : 4;
            std::memcpy(id,f,idLength);
            unsigned frameSize = version == 2 ?
                ((unsigned(f[3]) << 16) | (unsigned(f[4]) << 8) | f[5]) :
                (version == 4 ? ((f[4]&127u)<<21)|((f[5]&127u)<<14)|((f[6]&127u)<<7)|(f[7]&127u) :
                Be32(f + 4));
            const unsigned header = version == 2 ? 6 : 10;
            if (!frameSize || frameSize > end - pos - header) break;
            if (version == 2)
            {
                if (!std::strcmp(id,"TT2")) std::memcpy(id,"TIT2",5);
                else if (!std::strcmp(id,"TP1")) std::memcpy(id,"TPE1",5);
                else if (!std::strcmp(id,"TAL")) std::memcpy(id,"TALB",5);
                else if (!std::strcmp(id,"TCO")) std::memcpy(id,"TCON",5);
                else if (!std::strcmp(id,"TYE")) std::memcpy(id,"TYER",5);
            }
            if (id[0] == 'T' || !std::strcmp(id,"COMM"))
                SetFrame(m,id,f + header,frameSize);
            pos += header + frameSize;
        }
    }

    void ParseComments(const unsigned char* p, size_t size, MusicMetadata::Track* m)
    {
        if (!p || size < 8) return;
        unsigned vendor = Le32(p);
        if (vendor > size - 8) return;
        size_t pos = 4 + vendor;
        if (pos + 4 > size) return;
        unsigned count = Le32(p + pos); pos += 4;
        if (count > 2048) return;
        for (unsigned i = 0; i < count && pos + 4 <= size; ++i)
        {
            unsigned n = Le32(p + pos); pos += 4;
            if (!n || n > size - pos) return;
            const unsigned char* eq = static_cast<const unsigned char*>(
                std::memchr(p + pos,'=',n));
            if (eq)
            {
                const size_t key = static_cast<size_t>(eq - (p + pos));
                const char* value = reinterpret_cast<const char*>(eq + 1);
                const size_t valueSize = n - key - 1;
                char* out = nullptr; size_t cap = 0;
                char keyText[32] = {};
                Copy(keyText,sizeof(keyText),reinterpret_cast<const char*>(p+pos),key);
                for (size_t k=0;keyText[k];++k) if(keyText[k]>='a'&&keyText[k]<='z')keyText[k]-=32;
                if (!std::strcmp(keyText,"TITLE")) {out=m->title;cap=sizeof(m->title);}
                else if (!std::strcmp(keyText,"ARTIST")) {out=m->artist;cap=sizeof(m->artist);}
                else if (!std::strcmp(keyText,"ALBUM")) {out=m->album;cap=sizeof(m->album);}
                else if (!std::strcmp(keyText,"ALBUMARTIST") || !std::strcmp(keyText,"ALBUM ARTIST")) {out=m->albumArtist;cap=sizeof(m->albumArtist);}
                else if (!std::strcmp(keyText,"GENRE")) {out=m->genre;cap=sizeof(m->genre);}
                else if (!std::strcmp(keyText,"DATE") || !std::strcmp(keyText,"YEAR")) {out=m->year;cap=sizeof(m->year);}
                else if (!std::strcmp(keyText,"TRACKNUMBER")) {out=m->track;cap=sizeof(m->track);}
                else if (!std::strcmp(keyText,"DISCNUMBER")) {out=m->disc;cap=sizeof(m->disc);}
                else if (!std::strcmp(keyText,"COMPOSER")) {out=m->composer;cap=sizeof(m->composer);}
                else if (!std::strcmp(keyText,"COMMENT") || !std::strcmp(keyText,"DESCRIPTION")) {out=m->comment;cap=sizeof(m->comment);}
                if (out) Copy(out,cap,value,valueSize);
            }
            pos += n;
        }
    }

    void ReadFileTags(const char* path, MusicMetadata::Track* m)
    {
        FILE* f = std::fopen(path,"rb");
        if (!f) return;
        unsigned char* data = static_cast<unsigned char*>(std::malloc(2*1024*1024));
        if (!data) {std::fclose(f);return;}
        const size_t n = std::fread(data,1,2*1024*1024,f);
        unsigned char id3v1[128] = {};
        bool hasId3v1 = false;
        if (std::fseek(f, -128, SEEK_END) == 0)
            hasId3v1 = std::fread(id3v1, 1, sizeof(id3v1), f) == sizeof(id3v1) &&
                !std::memcmp(id3v1, "TAG", 3);
        std::fclose(f);
        if (n >= 10 && !std::memcmp(data,"ID3",3))
        {
            ParseId3(data,n,m);
            std::snprintf(m->codec,sizeof(m->codec),"MP3");
        }
        else if (n >= 4 && !std::memcmp(data,"fLaC",4))
        {
            std::snprintf(m->codec,sizeof(m->codec),"FLAC");
            size_t pos=4;
            while(pos+4<=n)
            {
                const unsigned type=data[pos]&127u;
                const unsigned len=(unsigned(data[pos+1])<<16)|(unsigned(data[pos+2])<<8)|data[pos+3];
                pos+=4;
                if(len>n-pos)break;
                if(type==0 && len==34)
                {
                    const unsigned char* si=data+pos;
                    const unsigned rate=(unsigned(si[10])<<12)|(unsigned(si[11])<<4)|(si[12]>>4);
                    const unsigned channels=((si[12]>>1)&7u)+1;
                    const unsigned long long samples=
                        (static_cast<unsigned long long>(si[13]&15u)<<32)|
                        (static_cast<unsigned long long>(si[14])<<24)|
                        (static_cast<unsigned long long>(si[15])<<16)|
                        (static_cast<unsigned long long>(si[16])<<8)|si[17];
                    if(rate && samples)
                    {
                        const unsigned seconds=static_cast<unsigned>(samples/rate);
                        std::snprintf(m->duration,sizeof(m->duration),"%u:%02u",seconds/60,seconds%60);
                        std::snprintf(m->technical,sizeof(m->technical),"%u Hz / %u ch",rate,channels);
                    }
                }
                if(type==4)ParseComments(data+pos,len,m);
                pos+=len;
                if(data[pos-len-4]&128u)break;
            }
        }
        else if (n >= 4 && !std::memcmp(data,"OggS",4))
        {
            std::snprintf(m->codec,sizeof(m->codec),"Ogg");
            for(size_t i=0;i+8<n;++i)
            {
                if(!std::memcmp(data+i,"OpusTags",8))
                {
                    ParseComments(data+i+8,n-i-8,m);
                    std::snprintf(m->codec,sizeof(m->codec),"Opus");
                    break;
                }
                if(i+7<n && data[i]==3 && !std::memcmp(data+i+1,"vorbis",6))
                {
                    ParseComments(data+i+7,n-i-7,m);
                    std::snprintf(m->codec,sizeof(m->codec),"Vorbis");
                    break;
                }
            }
        }
        else if (n >= 12 && !std::memcmp(data,"RIFF",4) &&
            !std::memcmp(data+8,"WAVE",4))
        {
            std::snprintf(m->codec,sizeof(m->codec),"WAV");
            for(size_t i=12;i+8<n;)
            {
                const unsigned len=Le32(data+i+4);
                if(len>n-i-8)break;
                if(!std::memcmp(data+i,"fmt ",4) && len>=16)
                {
                    const unsigned channels=data[i+10] | (data[i+11]<<8);
                    const unsigned rate=Le32(data+i+12);
                    const unsigned bits=data[i+22] | (data[i+23]<<8);
                    if(rate && channels && bits)
                        std::snprintf(m->technical,sizeof(m->technical),"%u Hz / %u ch / %u-bit",rate,channels,bits);
                }
                if(!std::memcmp(data+i,"data",4))
                {
                    unsigned rate=0,channels=0,bits=0;
                    for(size_t q=12;q+24<=i;)
                    {
                        const unsigned chunk=Le32(data+q+4);
                        if(chunk>n-q-8)break;
                        if(!std::memcmp(data+q,"fmt ",4) && chunk>=16)
                        {
                            channels=data[q+10] | (data[q+11]<<8);
                            rate=Le32(data+q+12);
                            bits=data[q+22] | (data[q+23]<<8);
                            break;
                        }
                        q+=8+chunk+(chunk&1u);
                    }
                    const unsigned bytesPerSecond=rate*channels*(bits/8);
                    if(bytesPerSecond)
                    {
                        const unsigned seconds=len/bytesPerSecond;
                        std::snprintf(m->duration,sizeof(m->duration),"%u:%02u",seconds/60,seconds%60);
                    }
                }
                if(!std::memcmp(data+i,"LIST",4) && len>=4 &&
                    !std::memcmp(data+i+8,"INFO",4))
                {
                    size_t p=i+16,end=i+8+len;
                    while(p+8<=end)
                    {
                        const unsigned field=Le32(data+p+4);
                        if(field>end-p-8)break;
                        const char* key=reinterpret_cast<const char*>(data+p);
                        char* out=nullptr;size_t cap=0;
                        if(!std::memcmp(key,"INAM",4)){out=m->title;cap=sizeof(m->title);}
                        else if(!std::memcmp(key,"IART",4)){out=m->artist;cap=sizeof(m->artist);}
                        else if(!std::memcmp(key,"IPRD",4)){out=m->album;cap=sizeof(m->album);}
                        else if(!std::memcmp(key,"IGNR",4)){out=m->genre;cap=sizeof(m->genre);}
                        else if(!std::memcmp(key,"ICRD",4)){out=m->year;cap=sizeof(m->year);}
                        if(out)Copy(out,cap,reinterpret_cast<const char*>(data+p+8),field);
                        p+=8+field+(field&1u);
                    }
                }
                i+=8+len+(len&1u);
            }
        }
        if (hasId3v1)
        {
            if (!m->title[0]) Copy(m->title,sizeof(m->title),
                reinterpret_cast<const char*>(id3v1+3),30);
            if (!m->artist[0]) Copy(m->artist,sizeof(m->artist),
                reinterpret_cast<const char*>(id3v1+33),30);
            if (!m->album[0]) Copy(m->album,sizeof(m->album),
                reinterpret_cast<const char*>(id3v1+63),30);
            if (!m->year[0]) Copy(m->year,sizeof(m->year),
                reinterpret_cast<const char*>(id3v1+93),4);
            if (!m->comment[0]) Copy(m->comment,sizeof(m->comment),
                reinterpret_cast<const char*>(id3v1+97),28);
            if (!m->genre[0])
            {
                char genre[8] = {};
                std::snprintf(genre,sizeof(genre),"%u",id3v1[127]);
                std::snprintf(m->genre,sizeof(m->genre),"ID3v1 genre %s",genre);
            }
        }
        std::free(data);
    }

    bool SaveImage(const unsigned char* data, size_t size, const char* path);

    int Base64Value(unsigned char c)
    {
        if(c>='A'&&c<='Z')return c-'A';
        if(c>='a'&&c<='z')return c-'a'+26;
        if(c>='0'&&c<='9')return c-'0'+52;
        if(c=='+')return 62;
        if(c=='/')return 63;
        return -1;
    }

    size_t DecodeBase64(const char* input,size_t length,unsigned char* output,size_t capacity)
    {
        unsigned accumulator=0,bits=0;
        size_t written=0;
        for(size_t i=0;i<length;++i)
        {
            if(input[i]=='=')break;
            const int value=Base64Value(static_cast<unsigned char>(input[i]));
            if(value<0)return 0;
            accumulator=(accumulator<<6)|static_cast<unsigned>(value);
            bits+=6;
            if(bits>=8)
            {
                bits-=8;
                if(written>=capacity)return 0;
                output[written++]=static_cast<unsigned char>((accumulator>>bits)&255u);
            }
        }
        return written;
    }

    bool ExtractFlacPictureBlock(const unsigned char* block,size_t length,const char* outputPath)
    {
        if(!block||length<32)return false;
        size_t p=4;
        const unsigned mime=Be32(block+p);p+=4;
        if(mime>length-p)return false;
        p+=mime;
        if(p+4>length)return false;
        const unsigned description=Be32(block+p);p+=4;
        if(description>length-p)return false;
        p+=description;
        if(p+20>length)return false;
        p+=16;
        const unsigned image=Be32(block+p);p+=4;
        if(image>length-p)return false;
        return SaveImage(block+p,image,outputPath);
    }

    bool ExtractOggCommentCover(const unsigned char* packet,size_t length,const char* outputPath)
    {
        if(!packet||length<8)return false;
        const unsigned vendor=Le32(packet);
        if(vendor>length-8)return false;
        size_t p=4+vendor;
        if(p+4>length)return false;
        const unsigned count=Le32(packet+p);p+=4;
        if(count>2048)return false;
        unsigned char* decoded=static_cast<unsigned char*>(std::malloc(2*1024*1024));
        if(!decoded)return false;
        bool found=false;
        for(unsigned i=0;i<count&&p+4<=length;++i)
        {
            const unsigned n=Le32(packet+p);p+=4;
            if(!n||n>length-p)break;
            const unsigned char* equals=static_cast<const unsigned char*>(
                std::memchr(packet+p,'=',n));
            if(equals)
            {
                const size_t key=static_cast<size_t>(equals-(packet+p));
                const char* value=reinterpret_cast<const char*>(equals+1);
                const size_t valueLength=n-key-1;
                if(key==22&&!std::memcmp(packet+p,"METADATA_BLOCK_PICTURE",22))
                {
                    const size_t decodedSize=DecodeBase64(value,valueLength,decoded,2*1024*1024);
                    found=decodedSize&&ExtractFlacPictureBlock(decoded,decodedSize,outputPath);
                }
                else if(key==8&&!std::memcmp(packet+p,"COVERART",8))
                {
                    const size_t decodedSize=DecodeBase64(value,valueLength,decoded,2*1024*1024);
                    found=decodedSize&&SaveImage(decoded,decodedSize,outputPath);
                }
            }
            p+=n;
            if(found)break;
        }
        std::free(decoded);
        return found;
    }

    bool SaveImage(const unsigned char* data, size_t size, const char* path)
    {
        const bool png = data && size >= 8 && std::memcmp(data,pngSignature,8) == 0;
        const bool jpeg = data && size >= 3 && data[0] == 0xFF &&
            data[1] == 0xD8 && data[2] == 0xFF;
        if (!png && !jpeg) return false;
        FILE* f=std::fopen(path,"wb");
        if(!f)return false;
        const bool ok=std::fwrite(data,1,size,f)==size;
        std::fclose(f);
        if(!ok)std::remove(path);
        return ok;
    }

    bool ExtractId3Cover(const unsigned char* b,size_t n,const char* out)
    {
        if(n<10||std::memcmp(b,"ID3",3))return false;
        const unsigned version=b[3];
        const unsigned tag=(b[6]&127u)<<21|(b[7]&127u)<<14|(b[8]&127u)<<7|(b[9]&127u);
        if(tag>n-10)return false;
        size_t p=10,end=10+tag;
        // ID3v2.2 uses six-byte frame headers and the older PIC frame.
        if(version==2)
        {
            while(p+6<=end)
            {
                const unsigned char* f=b+p;
                if(!f[0])break;
                const unsigned size=(unsigned(f[3])<<16)|(unsigned(f[4])<<8)|f[5];
                if(!size||size>end-p-6)break;
                if(!std::memcmp(f,"PIC",3))
                {
                    const unsigned char* d=f+6; size_t left=size;
                    if(left<5)break;
                    const unsigned enc=*d++; --left;
                    d+=3; left-=3;
                    ++d; --left;
                    if(enc==0||enc==3)
                    {
                        while(left&&*d){++d;--left;}
                        if(!left)break;
                        ++d;--left;
                    }
                    else
                    {
                        while(left>=2&&(d[0]||d[1])){d+=2;left-=2;}
                        if(left<2)break;
                        d+=2;left-=2;
                    }
                    if(SaveImage(d,left,out))return true;
                }
                p+=6+size;
            }
            return false;
        }
        while(p+10<=end)
        {
            const unsigned char* f=b+p;
            if(!f[0])break;
            const unsigned size=(version==4) ?
                ((f[4]&127u)<<21)|((f[5]&127u)<<14)|((f[6]&127u)<<7)|(f[7]&127u) :
                Be32(f+4);
            if(!size||size>end-p-10)break;
            if(!std::memcmp(f,"APIC",4))
            {
                const unsigned char* d=f+10;size_t left=size;
                if(left<5)break;
                const unsigned enc=*d++;--left;
                while(left&&*d){++d;--left;} if(!left)break;
                ++d;--left;
                if(!left)break;
                ++d;--left;
                if(enc==0||enc==3){while(left&&*d){++d;--left;}if(!left)break;++d;--left;}
                else {while(left>=2&&(d[0]||d[1])){d+=2;left-=2;}if(left<2)break;d+=2;left-=2;}
                if(SaveImage(d,left,out))return true;
            }
            p+=10+size;
        }
        return false;
    }
    bool ExtractM4aCoverBytes(const unsigned char* data, size_t size, const char* outputPath)
    {
        if (!data || size < 16) return false;
        for (size_t p = 4; p + 16 <= size; ++p)
        {
            if (std::memcmp(data + p, "covr", 4) != 0) continue;
            const unsigned coverSize = Be32(data + p - 4);
            const size_t limit = coverSize >= 8 &&
                coverSize <= size - (p - 4) ? p - 4 + coverSize : size;
            for (size_t q = p + 4; q + 16 <= limit; ++q)
            {
                if (std::memcmp(data + q, "data", 4) != 0) continue;
                const unsigned atomSize = Be32(data + q - 4);
                if (atomSize < 16 || atomSize > limit - (q - 4)) continue;
                if (SaveImage(data + q + 12, atomSize - 16, outputPath))
                    return true;
            }
        }
        return false;
    }
}

namespace MusicMetadata
{
    void Read(const char* path,const char* fallbackTitle,Track* output)
    {
        if(!output)return;
        std::memset(output,0,sizeof(*output));
        if(fallbackTitle)std::snprintf(output->title,sizeof(output->title),"%s",fallbackTitle);
        if(Ext(path,".m4a"))
        {
            M4AAdapter::Metadata m={};
            if(M4AAdapter::ReadMetadata(path,&m))
            {
                if(m.title[0])std::snprintf(output->title,sizeof(output->title),"%s",m.title);
                std::snprintf(output->artist,sizeof(output->artist),"%s",m.artist);
                std::snprintf(output->album,sizeof(output->album),"%s",m.album);
                std::snprintf(output->year,sizeof(output->year),"%s",m.year);
                std::snprintf(output->comment,sizeof(output->comment),"%s",m.comment);
                std::snprintf(output->genre,sizeof(output->genre),"%s",m.genre);
                std::snprintf(output->codec,sizeof(output->codec),"M4A/AAC");
                std::snprintf(output->technical,sizeof(output->technical),"%s",m.technical);
                std::snprintf(output->duration,sizeof(output->duration),"%s",m.duration);
            }
        }
        else ReadFileTags(path,output);
        if(!output->codec[0])
            std::snprintf(output->codec,sizeof(output->codec),"%s",
                Ext(path,".bcstm")?"BCSTM":Ext(path,".aac")?"AAC":
                Ext(path,".opus")?"Opus":Ext(path,".opuz")?"OPUZ":
                Ext(path,".msu")?"MSU-1":"Audio");
    }

    bool ExtractCover(const char* path,const char* outputPath)
    {
        if(!path||!outputPath)return false;
        FILE* f=std::fopen(path,"rb");
        if(!f)return false;
        unsigned char* data=static_cast<unsigned char*>(std::malloc(2*1024*1024));
        if(!data){std::fclose(f);return false;}
        const size_t n=std::fread(data,1,2*1024*1024,f);
        bool ok=ExtractId3Cover(data,n,outputPath);
        if(!ok && n>=4 && !std::memcmp(data,"OggS",4))
        {
            for(size_t p=0;p+8<n;++p)
            {
                if(!std::memcmp(data+p,"OpusTags",8))
                    { ok=ExtractOggCommentCover(data+p+8,n-p-8,outputPath); if(ok)break; }
                else if(p+7<n && data[p]==3 && !std::memcmp(data+p+1,"vorbis",6))
                    { ok=ExtractOggCommentCover(data+p+7,n-p-7,outputPath); if(ok)break; }
            }
        }
        if(!ok&&n>=4&&!std::memcmp(data,"fLaC",4))
        {
            size_t p=4;
            while(p+4<=n)
            {
                const unsigned type=data[p]&127u;
                const unsigned len=(unsigned(data[p+1])<<16)|(unsigned(data[p+2])<<8)|data[p+3];
                p+=4;if(len>n-p)break;
                if(type==6&&len>=32)
                {
                    size_t q=p+4;
                    const unsigned mime=Be32(data+q);q+=4+mime;
                    if(q+4>p+len)break;
                    const unsigned desc=Be32(data+q);q+=4+desc;
                    if(q+20>p+len)break;
                    q+=16;
                    const unsigned image=Be32(data+q);q+=4;
                    if(image<=p+len-q)ok=SaveImage(data+q,image,outputPath);
                    if(ok)break;
                }
                const bool last=(data[p-4]&128u)!=0;
                p+=len;
                if(last)break;
            }
        }
        if(!ok && Ext(path,".m4a"))
        {
            ok = ExtractM4aCoverBytes(data, n, outputPath);
            if (!ok && std::fseek(f, 0, SEEK_END) == 0)
            {
                const long fileSize = std::ftell(f);
                if (fileSize > 2 * 1024 * 1024 &&
                    std::fseek(f, fileSize - 2 * 1024 * 1024, SEEK_SET) == 0)
                {
                    const size_t tailSize = std::fread(data, 1, 2 * 1024 * 1024, f);
                    ok = ExtractM4aCoverBytes(data, tailSize, outputPath);
                }
            }
        }
        std::fclose(f);
        std::free(data);
        return ok;
    }
}
