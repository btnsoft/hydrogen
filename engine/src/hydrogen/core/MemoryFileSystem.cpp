#include "MemoryFileSystem.h"
#include "file.h"
#include <stdio.h>
#include <string.h>

namespace hydrogen
{
    namespace file
    {
        static bool sameName(const char* a, const char* b)
        {
            // case-insensitive, '\\' and '/' are equal
            for (;; ++a, ++b)
            {
                char ca = *a == '\\' ? '/' : (char)tolower(*a);
                char cb = *b == '\\' ? '/' : (char)tolower(*b);
                if (ca != cb)
                    return false;
                if (!ca)
                    return true;
            }
        }

        class fileHandleMemory: public fileHandle
        {
        public:
            fileHandleMemory(FileSystem* fs, const EmbeddedFile* file): fileHandle(fs), _file(file), _pos(0) {}

            void release() override { delete this; }

            unsigned int read(void* dest, unsigned int size) override
            {
                unsigned int left = _file->size - _pos;
                if (size > left)
                    size = left;
                memcpy(dest, _file->data + _pos, size);
                _pos += size;
                return size;
            }

            unsigned int write(const void* src, unsigned int size) override { return 0; }
            unsigned int getSize() const override { return _file->size; }
            unsigned int tell() const override { return _pos; }

            int seek(unsigned int offset, int whence) override
            {
                long pos = 0;
                switch (whence)
                {
                    case SEEK_SET: pos = (long)offset; break;
                    case SEEK_CUR: pos = (long)_pos + (int)offset; break;
                    case SEEK_END: pos = (long)_file->size + (int)offset; break;
                    default: return -1;
                }
                if (pos < 0 || pos > (long)_file->size)
                    return -1;
                _pos = (unsigned int)pos;
                return 0;
            }

        private:
            const EmbeddedFile* _file;
            unsigned int _pos;
        };

        MemoryFileSystem::MemoryFileSystem(): FileSystem(true)
        {
        }

        void MemoryFileSystem::add(const EmbeddedFile* files, int count)
        {
            for (int i = 0; i < count; ++i)
                _files.push_back(files + i);
        }

        void MemoryFileSystem::reset()
        {
            _files.clear();
        }

        const EmbeddedFile* MemoryFileSystem::find(const char* name) const
        {
            for (size_t i = 0; i < _files.size(); ++i)
                if (sameName(_files[i]->name, name))
                    return _files[i];
            return 0;
        }

        bool MemoryFileSystem::readFile(const char* name, file::buffer& bf) const
        {
            const EmbeddedFile* f = find(name);
            if (!f)
                return false;
            bf.data.assign(f->data, f->data + f->size);
            return true;
        }

        FileSystem::status MemoryFileSystem::_read(const char* file, file::buffer& bf, error_policy ep)
        {
            if (readFile(file, bf))
                return status_ok;
            handleErrorPolicy(ep, "can't find embedded file: %s", file);
            return status_error;
        }

        FileSystem::status MemoryFileSystem::_open(const char* file, const char* mode, error_policy ep, file::fileHandle*& fh)
        {
            const EmbeddedFile* f = find(file);
            if (f)
            {
                fh = new fileHandleMemory(this, f);
                return status_ok;
            }
            handleErrorPolicy(ep, "can't find embedded file: %s", file);
            return status_error;
        }

        bool MemoryFileSystem::_isExists(const char* file)
        {
            return find(file) != 0;
        }
    }
}
