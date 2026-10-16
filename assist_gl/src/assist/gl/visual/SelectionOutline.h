#pragma once
#include <algorithm>
#include <vector>

namespace assist::gl {
// Horizontal runs in framebuffer coordinates, for a silhouette outside the mask.
struct OutlineRun { int x, y, width; };
// Convert the already-rendered, depth-tested picking IDs into a silhouette.
// IDs are 1-based indices into the renderer's pickModels list; index zero is
// background. This avoids rendering selected textured/shaded geometry TWICE.
// Selected parts obscured by another surface are intentionally not outlined.
inline std::vector<unsigned char> selectedIdMask(
    const std::vector<unsigned char>& pickIds,
    const std::vector<unsigned char>& selectedById)
{
    std::vector<unsigned char> mask(pickIds.size(), 0);
    for (size_t i = 0; i < pickIds.size(); ++i) {
        const unsigned id = pickIds[i];
        if (id > 0 && id <= selectedById.size() && selectedById[id - 1])
            mask[i] = 1;
    }
    return mask;
}

inline std::vector<OutlineRun> selectionOutline(const std::vector<unsigned char> & mask,
                                               int width, int height, int radius = 2) {
    if (width <= 0 || height <= 0 || mask.size() != size_t(width) * height) return {};
    std::vector<unsigned char> border(mask.size(), 0);
    auto selected = [&](int x, int y) {
        return x >= 0 && y >= 0 && x < width && y < height && mask[size_t(y)*width+x] != 0;
    };
    for (int y=0; y<height; ++y) for (int x=0; x<width; ++x) {
        if (!selected(x,y)) continue;
        if (selected(x-1,y) && selected(x+1,y) && selected(x,y-1) && selected(x,y+1)) continue;
        for (int j=std::max(0,y-radius); j<std::min(height,y+radius+1); ++j)
            for (int i=std::max(0,x-radius); i<std::min(width,x+radius+1); ++i)
                if (!selected(i,j)) border[size_t(j)*width+i] = 1;
    }
    std::vector<OutlineRun> runs;
    for (int y=0; y<height; ++y) for (int x=0; x<width;) {
        if (!border[size_t(y)*width+x]) { ++x; continue; }
        int start=x;
        while (x<width && border[size_t(y)*width+x]) ++x;
        runs.push_back({start,y,x-start});
    }
    return runs;
}
}
