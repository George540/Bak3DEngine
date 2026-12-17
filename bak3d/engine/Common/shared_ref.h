/* ===========================================================================
The MIT License (MIT)

Copyright (c) 2022-2026 George Mavroeidis - GeoGraphics

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
=========================================================================== */

#pragma once

#include <cstddef>
#include <memory>

/*
 * Hot-swappable resource handle. Used for Asset types (Asset module) and GPU resources (Renderer module).
 */
template<typename T>
struct ResourceRef
{
    T* resource = nullptr;

    explicit ResourceRef(T* a) : resource(a) {}
    ResourceRef(const ResourceRef&) = delete;
    ResourceRef& operator=(const ResourceRef&) = delete;
    ~ResourceRef() { delete resource; }

    T* operator->() const { return resource; }
    T& operator*() const { return *resource; }
    bool is_valid() const { return resource != nullptr; }

    // Replace the object. Every handle sharing this holder sees the new one immediately.
    void swap(T* new_resource)
    {
        delete resource;
        resource = new_resource;
    }
};

/**
 * Additional indirection layer for shared ref and ref counted pointer style assets.
 * Mainly helps for cutting directly through the reference access without needing to get reference for every call.
 */
template<typename T>
class SharedResourceRef
{
public:
    SharedResourceRef() = default;
    SharedResourceRef(std::nullptr_t) {}
    explicit SharedResourceRef(ResourceRef<T>* ref) : m_ref(ref) {}
    SharedResourceRef(std::shared_ptr<ResourceRef<T>> ref) : m_ref(std::move(ref)) {}
    SharedResourceRef(const SharedResourceRef& other) : m_ref(other.m_ref) {}
    SharedResourceRef(SharedResourceRef&& other) noexcept : m_ref(std::move(other.m_ref)) {}

    SharedResourceRef& operator=(const SharedResourceRef& other) { if (this != &other) m_ref = other.m_ref; return *this; }
    SharedResourceRef& operator=(SharedResourceRef&& other) noexcept { if (this != &other) m_ref = std::move(other.m_ref); return *this; }
    SharedResourceRef& operator=(std::nullptr_t) { m_ref = nullptr; return *this; }

    T* operator->() const { return m_ref->resource; } // Check with is_valid() when used to dereference
    T& operator*() const { return *m_ref->resource; }
    explicit operator bool() const { return m_ref && m_ref->is_valid(); }

    bool is_valid() const { return m_ref && m_ref->is_valid(); }
    std::shared_ptr<ResourceRef<T>> ref() const { return m_ref; }

private:
    std::shared_ptr<ResourceRef<T>> m_ref;
};

/**
 * Easy use for resource ref making.
 */
template<typename T>
SharedResourceRef<T> make_asset_ref(T* asset)
{
    return std::make_shared<ResourceRef<T>>(asset);
}