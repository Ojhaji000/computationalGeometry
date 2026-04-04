#include <iostream>
#include <array>
#include <cstdlib>
#include <utility> // for std::swap

constexpr int X = 0;
constexpr int Y = 1;
constexpr int DIM = 2;

using tPointi = std::array<int, DIM>;

struct tVertexStructure;
using tVertex = tVertexStructure*;

struct tVertexStructure
{
    int     vnum{};      // index of vertex
    tPointi v{};         // coordinates
    bool    ear{};       // true iff this vertex is an ear
    tVertex next{nullptr};
    tVertex prev{nullptr};
};

/* ---------- Memory Helpers ---------- */

template <typename T>
T* NEW_NODE()
{
    T* p = new (std::nothrow) T();
    if (!p)
    {
        std::cerr << "Out of memory!\n";
        std::exit(EXIT_FAILURE);
    }
    return p;
}

inline void ADD(tVertex& head, tVertex p)
{
    if (head)
    {
        p->next = head;
        p->prev = head->prev;
        head->prev->next = p;
        head->prev = p;
    }
    else
    {
        head = p;
        head->next = head;
        head->prev = head;
    }
}

/* ---------- Polygon Triangulator ---------- */

class PolygonTriangulator
{
public:
    tVertex vertices = nullptr;   // head of circular doubly linked list
    int nvertices = 0;

    ~PolygonTriangulator()
    {
        Clear();
    }

    /* ---------- Construction ---------- */

    tVertex MakeVertex(int index, int x, int y)
    {
        tVertex p = NEW_NODE<tVertexStructure>();
        p->vnum = index;
        p->v[X] = x;
        p->v[Y] = y;
        p->ear = false;
        p->next = nullptr;
        p->prev = nullptr;
        return p;
    }

    void AddVertex(int index, int x, int y)
    {
        tVertex p = MakeVertex(index, x, y);
        ADD(vertices, p);
        ++nvertices;
    }

    // Build a rectangle in counterclockwise order:
    // (x0,y0) -> (x1,y0) -> (x1,y1) -> (x0,y1)
    void BuildRectangle(int x0, int y0, int x1, int y1)
    {
        Clear();

        AddVertex(0, x0, y0);
        AddVertex(1, x1, y0);
        AddVertex(2, x1, y1);
        AddVertex(3, x0, y1);

        EnsureCCW();
    }

    void Clear()
    {
        if (!vertices) return;

        tVertex start = vertices;
        tVertex v = vertices->next;

        while (v != start)
        {
            tVertex next = v->next;
            delete v;
            v = next;
        }

        delete start;
        vertices = nullptr;
        nvertices = 0;
    }

    /* ---------- Geometry ---------- */

    int Area2(const tPointi& a, const tPointi& b, const tPointi& c) const
    {
        return (b[X] - a[X]) * (c[Y] - a[Y]) -
               (c[X] - a[X]) * (b[Y] - a[Y]);
    }

    bool Left(const tPointi& a, const tPointi& b, const tPointi& c) const
    {
        return Area2(a, b, c) > 0;
    }

    bool LeftOn(const tPointi& a, const tPointi& b, const tPointi& c) const
    {
        return Area2(a, b, c) >= 0;
    }

    bool Collinear(const tPointi& a, const tPointi& b, const tPointi& c) const
    {
        return Area2(a, b, c) == 0;
    }

    bool Xor(bool x, bool y) const
    {
        return x != y;
    }

    bool Between(const tPointi& a, const tPointi& b, const tPointi& c) const
    {
        if (!Collinear(a, b, c))
            return false;

        // If ab not vertical, check x; else check y.
        if (a[X] != b[X])
        {
            return ((a[X] <= c[X]) && (c[X] <= b[X])) ||
                   ((a[X] >= c[X]) && (c[X] >= b[X]));
        }
        else
        {
            return ((a[Y] <= c[Y]) && (c[Y] <= b[Y])) ||
                   ((a[Y] >= c[Y]) && (c[Y] >= b[Y]));
        }
    }

    bool IntersectProp(const tPointi& a, const tPointi& b,
                       const tPointi& c, const tPointi& d) const
    {
        // Eliminate improper cases.
        if (Collinear(a, b, c) || Collinear(a, b, d) ||
            Collinear(c, d, a) || Collinear(c, d, b))
            return false;

        return Xor(Left(a, b, c), Left(a, b, d)) &&
               Xor(Left(c, d, a), Left(c, d, b));
    }

    bool Intersect(const tPointi& a, const tPointi& b,
                   const tPointi& c, const tPointi& d) const
    {
        if (IntersectProp(a, b, c, d))
            return true;

        return Between(a, b, c) || Between(a, b, d) ||
               Between(c, d, a) || Between(c, d, b);
    }

    bool InCone(tVertex a, tVertex b) const
    {
        tVertex a0 = a->prev;
        tVertex a1 = a->next;

        // If a is convex
        if (LeftOn(a->v, a1->v, a0->v))
        {
            return Left(a->v, b->v, a0->v) &&
                   Left(b->v, a->v, a1->v);
        }

        // If a is reflex
        return !(LeftOn(a->v, b->v, a1->v) &&
                 LeftOn(b->v, a->v, a0->v));
    }

    bool Diagonalie(tVertex a, tVertex b) const
    {
        tVertex c = vertices;

        do
        {
            tVertex c1 = c->next;

            // Skip edges incident to a or b
            if ((c != a) && (c1 != a) &&
                (c != b) && (c1 != b) &&
                Intersect(a->v, b->v, c->v, c1->v))
            {
                return false;
            }

            c = c->next;
        } while (c != vertices);

        return true;
    }

    bool Diagonal(tVertex a, tVertex b) const
    {
        return InCone(a, b) && InCone(b, a) && Diagonalie(a, b);
    }

    int AreaPoly2() const
    {
        if (!vertices || nvertices < 3)
            return 0;

        int sum = 0;
        tVertex p = vertices;     // fixed vertex
        tVertex a = p->next;      // moving vertex

        do
        {
            sum += Area2(p->v, a->v, a->next->v);
            a = a->next;
        } while (a->next != vertices);

        return sum;
    }

    void EnsureCCW()
    {
        // If polygon is clockwise, reverse the circular list
        if (AreaPoly2() < 0)
        {
            tVertex v = vertices;
            do
            {
                tVertex oldNext = v->next;
                std::swap(v->next, v->prev);
                v = oldNext;
            } while (v != vertices);
        }
    }

    /* ---------- Ear Clipping ---------- */

    void EarInit()
    {
        if (!vertices) return;

        tVertex v1 = vertices;
        do
        {
            tVertex v2 = v1->next;
            tVertex v0 = v1->prev;
            v1->ear = Diagonal(v0, v2);
            v1 = v1->next;
        } while (v1 != vertices);
    }

    void PrintDiagonal(tVertex a, tVertex b) const
    {
        std::cout << "Diagonal: v" << a->vnum
                  << " (" << a->v[X] << ", " << a->v[Y] << ")  <-->  "
                  << "v" << b->vnum
                  << " (" << b->v[X] << ", " << b->v[Y] << ")\n";
    }

    bool Triangulate()
    {
        if (!vertices || nvertices < 3)
        {
            std::cerr << "Polygon has fewer than 3 vertices.\n";
            return false;
        }

        if (nvertices == 3)
        {
            std::cout << "Polygon is already a triangle.\n";
            return true;
        }

        EarInit();

        int n = nvertices;

        while (n > 3)
        {
            bool earFound = false;
            tVertex v2 = vertices;

            do
            {
                if (v2->ear)
                {
                    // Five consecutive vertices around v2
                    tVertex v3 = v2->next;
                    tVertex v4 = v3->next;
                    tVertex v1 = v2->prev;
                    tVertex v0 = v1->prev;

                    // (v1, v3) is a diagonal
                    PrintDiagonal(v1, v3);

                    // Update ear status of adjacent vertices
                    v1->ear = Diagonal(v0, v3);
                    v3->ear = Diagonal(v1, v4);

                    // Remove ear vertex v2 from list
                    v1->next = v3;
                    v3->prev = v1;

                    if (v2 == vertices)
                        vertices = v3;

                    delete v2;
                    --n;
                    --nvertices;
                    earFound = true;
                    break;
                }

                v2 = v2->next;
            } while (v2 != vertices);

            if (!earFound)
            {
                std::cerr << "No ear found. Polygon may be invalid or not simple.\n";
                return false;
            }
        }

        std::cout << "Triangulation finished.\n";
        return true;
    }

    /* ---------- Debug / Printing ---------- */

    void PrintVertices() const
    {
        if (!vertices)
        {
            std::cout << "No vertices stored.\n";
            return;
        }

        std::cout << "Vertices in circular doubly linked list:\n";

        tVertex v = vertices;
        do
        {
            std::cout << "v" << v->vnum
                      << " = (" << v->v[X] << ", " << v->v[Y] << ")"
                      << ", ear = " << (v->ear ? "true" : "false")
                      << '\n';
            v = v->next;
        } while (v != vertices);

        std::cout << "Signed Area * 2 = " << AreaPoly2() << "\n";
    }
};

/* ---------- Main ---------- */

int main()
{
    PolygonTriangulator pt;

    // Hardcoded rectangle: (0,0), (10,0), (10,5), (0,5)
    pt.BuildRectangle(0, 0, 10, 5);

    std::cout << "Before triangulation:\n";
    pt.PrintVertices();
    std::cout << '\n';

    pt.Triangulate();
    std::cout << '\n';

    std::cout << "After triangulation step(s), remaining polygon:\n";
    pt.PrintVertices();

    return 0;
}
