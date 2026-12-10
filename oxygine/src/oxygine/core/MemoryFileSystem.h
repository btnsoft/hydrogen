#pragma once
#include "../oxygine-include.h"
#include "FileSystem.h"
#include <vector>

namespace oxygine
{
    namespace file
    {
        /** A file compiled into the binary, see tools/embed_files.py */
        struct EmbeddedFile
        {
            const char* name;
            const unsigned char* data;
            unsigned int size;
        };

        /** Read-only file system over files kept in memory. The file data must outlive it. */
        class MemoryFileSystem: public FileSystem
        {
        public:
            MemoryFileSystem();

            void add(const EmbeddedFile* files, int count);
            void reset();

            const EmbeddedFile* find(const char* name) const;
            bool readFile(const char* name, file::buffer& bf) const;

        protected:
            std::vector<const EmbeddedFile*> _files;

            status _read(const char* file, file::buffer&, error_policy ep) override;
            status _open(const char* file, const char* mode, error_policy ep, file::fileHandle*& fh) override;
            status _deleteFile(const char* file) override { return status_error; }
            status _makeDirectory(const char* file) override { return status_error; }
            status _deleteDirectory(const char* file) override { return status_error; }
            status _renameFile(const char* src, const char* dest) override { return status_error; }
            bool _isExists(const char* file) override;
        };
    }
}
