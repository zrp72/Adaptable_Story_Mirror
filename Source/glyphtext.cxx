#include "glyphtext.h"

size_t 
umap_glyph_hash(void* gp, size_t umap_cap){
	glyph* g = static_cast<glyph*>(gp);
	size_t u = g->unicode;
	size_t r = g->style.color.r << 1;
	size_t gr = g->style.color.g * 5;
	size_t b = g->style.color.b / 30;
	size_t a = g->style.color.a + 44;
	size_t bi = g->style.bold + g->style.italic * 2;
	size_t s = g->style.size >> 1;
	return (u + r + gr + b + a + bi + s) % umap_cap;
}

void
glyph_free(void* g){
	return;
}

int
glyph_compare(const void* p1, const void* p2){
	const glyph* g1 = static_cast<const glyph*>(p1);
	const glyph* g2 = static_cast<const glyph*>(p2);
	if(g1->unicode != g2->unicode){return 1;}
	if(g1->style.font != g2->style.font){return 1;}
	if(g1->style.color.r != g2->style.color.r){return 1;}
	if(g1->style.color.g != g2->style.color.g){return 1;}
	if(g1->style.color.b != g2->style.color.b){return 1;}
	if(g1->style.color.a != g2->style.color.a){return 1;}
	if(g1->style.bold != g2->style.bold){return 1;}
	if(g1->style.italic != g2->style.italic){return 1;}
	if(g1->style.size != g2->style.size){return 1;}
	return 0;
}

bool glyph::operator==(const glyph& other) const{
	if(unicode != other.unicode){return false;}
	if(style.font != other.style.font){return false;}
	if(style.color.r != other.style.color.r){return false;}
	if(style.color.g != other.style.color.g){return false;}
	if(style.color.b != other.style.color.b){return false;}
	if(style.color.a != other.style.color.a){return false;}
	if(style.bold != other.style.bold){return false;}
	if(style.italic != other.style.italic){return false;}
	if(style.size != other.style.size){return false;}
	return true;
}

bool glyph::operator<(const glyph& other) const{
	if(unicode < other.unicode){return true;}
	if(style.color.r < other.style.color.r){return true;}
	if(style.color.g < other.style.color.g){return true;}
	if(style.color.b < other.style.color.b){return true;}
	if(style.color.a < other.style.color.a){return true;}
	if(style.bold != other.style.bold){return true;}
	if(style.italic != other.style.italic){return true;}
	if(style.size < other.style.size){return true;}
	return false;
}

size_t glyph_hash::operator()(const glyph& glyph) const{
	//TODO: Learn how to write a good hash function
	size_t u = glyph.unicode;
	size_t r = glyph.style.color.r << 1;
	size_t g = glyph.style.color.g * 5;
	size_t b = glyph.style.color.b / 30;
	size_t a = glyph.style.color.a + 44;
	size_t bi = glyph.style.bold + glyph.style.italic * 2;
	size_t s = glyph.style.size >> 1;
	return u + r + g + b + a + bi + s;
}

void glyphtext::word::clear(){
	glyphs.clear();
	length = 0;
}

void glyphtext::line::clear(){
	words.clear();
	length = 0;
}

//Takes width and height to create a vector<vector<bool>>(a grid of pixels either available or used)
packing_grid::packing_grid(size_t w, size_t h):width(w), height(h){
	for(int x = 0; x < width; ++x){
		std::vector<bool> column;
		for(int y = 0; y < height; ++y){
			column.push_back(false);
		}
		pixels.push_back(column);
	}
}

//Returns an xy pixel location for where the object can fit from its top left corner.
//Padding should always be an even number.
//If no position is found, the returned point will be -1, -1
std::pair<int, int>
packing_grid::find_space(int w, int h, int padding){
	while(this->x + w + padding < this->width){
		while(this->y + h + padding < this->height){
			//debug("Checking availability of pixel (" << x << ',' << y << ")\n");
			if( pixels.at(x).at(y) ){
				y += 1;
				continue;
			}
			if( pixels.at(x).at(y + h + padding) ){
				y += h + padding + 1;
				continue;
			}

			bool collision = false;
			int py = 1;
			while( py < h + padding ){
				//debug("Checking viability of point (" << x << ',' << y << ") at py (" << py << ")\n");
				collision = pixels.at(x).at(y + py);
				if(collision){ break; }
				py += 1;
			}
			if(collision){
				y += py + 1;
				continue;
			}

			y += h + padding;
			return {x + (padding / 2), y + (padding / 2)};
		}
		y = 0;
		x += 1;
	}
	return {-1, -1};
}

//Takes the x, y, width, height, and padding of the space being used.
//Will return false if given area goes beyond pixel grid bounds.
bool packing_grid::use_pixels(int x, int y, int w, int h, int padding){
	if( (x - padding/2) < 0 || (y - padding/2) < 0 ){
		return false;
	}
	for(int px = 0 - padding/2; px < w + padding; px++){
		if( x + px + padding >= width ){ return false; }
		for(int py = 0 - padding/2; py < h + padding; py++){
			if( y + py + padding >= height ){ return false; }
			pixels.at(x + px).at(y + py) = true;
		}
	}
	return true;
}

//The passed directory is where all ttf font files should reside.
//This function assumes that glyph font names will match their filenames.
//
//Takes a vector of every glyph to rasterize and a map to store atlas textures.
//
//Atlas name defines what the rasterized glyphs will store their atlas tags as.
//Given atlas name will be followed by the number related to its iteration, starting at 1.
//
//Return an unordered map of glyphs to their rasterized positions and data.
std::unordered_map<glyph, rasterized_glyph, glyph_hash>
rasterize_glyph_atlas(std::filesystem::path directory, struct umap* glyphs, 
	SDL_Renderer* renderer, std::unordered_map<std::string, SDL_Texture*>& container, 
	std::string atlas_name, int atlas_w, int atlas_h){

	std::filesystem::path original_directory = SDL_GetBasePath();
	if(!std::filesystem::exists(directory)){
		debug("Passed directory does not exist: " << directory << '\n');
		return {};
	}
	std::filesystem::current_path(directory);
	debug("Moved to directory: " << std::filesystem::current_path() << '\n');

	std::unordered_map<glyph, rasterized_glyph, glyph_hash> rasterized_glyphs;
	std::unordered_map<std::string, TTF_Font*> cached_fonts;

	int atlas_iteration = 1;
	std::string atlas_tag = atlas_name + std::to_string(atlas_iteration);

	packing_grid packing_container(atlas_w, atlas_h);
	SDL_Surface* atlas = SDL_CreateSurface(atlas_w, atlas_h, SDL_PIXELFORMAT_RGBA8888);

	int glyph_index = 0;
	while(glyph_index < glyphs->hash_count){
		glyph* gp = static_cast<glyph*>( umap_at(glyphs, glyph_index) );
		glyph& active_glyph = *gp;
		debug("Printing glyph " << glyph_index << ", \"" << (char)active_glyph.unicode << "\" ");

		if(!cached_fonts.contains(active_glyph.style.font)){
			std::filesystem::path path(active_glyph.style.font);
			if(!path.has_extension()){
				path += ".ttf";
			}else if(path.extension() != ".ttf"){
				debug("Attempted to rasterize glyph with unknown font file type(not .ttf): " << path << '\n');
				return rasterized_glyphs;
			}
			
			if(!std::filesystem::exists(path)){
				debug("Cannot find font file \"" << active_glyph.style.font << "\".\n");
				continue;
			}

			TTF_Font* font = TTF_OpenFont(path.string().data(), 24);
			TTF_SetFontKerning(font, true);
			cached_fonts.emplace(active_glyph.style.font, font);
		}

		TTF_Font* font = cached_fonts.at(active_glyph.style.font);
		if(active_glyph.style.bold){TTF_SetFontStyle(font, TTF_STYLE_BOLD);}
		if(active_glyph.style.italic){TTF_SetFontStyle(font, TTF_STYLE_ITALIC);}
		if(active_glyph.style.bold && active_glyph.style.italic){TTF_SetFontStyle(font, TTF_STYLE_BOLD | TTF_STYLE_ITALIC);}
		TTF_SetFontSize(font, active_glyph.style.size);
		if(!TTF_FontHasGlyph(font, active_glyph.unicode)){
			debug("Font \"" << active_glyph.style.font << "\" does not contain glyph: " << char(active_glyph.unicode) << '\n');
			continue;
		}
		SDL_Surface* g = TTF_RenderGlyph_Blended(font, active_glyph.unicode, active_glyph.style.color);
		TTF_SetFontStyle(font, TTF_STYLE_NORMAL);

		if(g == nullptr){
			debug("Failed to load glyph surface.\n");
			continue;
		}

		rasterized_glyph rg{};
		TTF_GetGlyphMetrics(font, active_glyph.unicode,
			&rg.min_x,
			&rg.max_x,
			&rg.min_y,
			&rg.max_y,
			&rg.advance
		);
		rg.descent = TTF_GetFontDescent(font);
		rg.ascent = TTF_GetFontAscent(font);
		if(TTF_GetFontKerning(font)){
			int gi = 0;
			while(glyph_index < glyphs->hash_count){
				glyph* gl = static_cast<glyph*>( umap_at(glyphs, gi) );
				glyph& g = *gl;
				if(!rg.kerning.contains(g.unicode) && TTF_FontHasGlyph(font, g.unicode)){
					int kerning;
					TTF_GetGlyphKerning(font, g.unicode, active_glyph.unicode, &kerning);
					if(kerning != 0){
						rg.kerning.emplace(g.unicode, kerning);
					}
				}
				gi += 1;
			}
		}else{
			debug("Kerning is disabled for font " << active_glyph.style.font << '\n');
		}

		auto dst = packing_container.find_space(g->w, g->h, 2);
		if(dst.first == -1){

			SDL_Texture* a = SDL_CreateTextureFromSurface(renderer, atlas);
			container.emplace(atlas_tag, a);
			SDL_ClearSurface(atlas, 0, 0, 0, 0);
			atlas_iteration += 1;
			atlas_tag = atlas_name + std::to_string(atlas_iteration);

			packing_container = packing_grid(atlas_w, atlas_h);
			dst = packing_container.find_space(g->w, g->h, 2);
			if(dst.first == -1){
				debug("Glyph is larger than glyph atlas bounds.");
				continue;
			}
		}
		if(!packing_container.use_pixels(dst.first, dst.second, g->w, g->h, 2)){
			debug("Attempted to pack glyph outside pixel bounds.");
		}
		SDL_Rect dstrect(dst.first, dst.second, g->w, g->h);
		SDL_BlitSurface(g, NULL, atlas, &dstrect);

		SDL_RectToFRect(&dstrect, &rg.position_on_atlas);
		rg.atlas_tag = atlas_tag;
		rg.unicode = active_glyph.unicode;

		if(!rasterized_glyphs.contains(active_glyph)){
			rasterized_glyphs.emplace(active_glyph, rg);
			debug("(Succesfully rasterized)\n");
		} else {
			debug("(Already rasterized)\n");
		}
		glyph_index += 1;
	}
	SDL_Texture* a = SDL_CreateTextureFromSurface(renderer, atlas);
	container.emplace(atlas_tag, a);
	SDL_DestroySurface(atlas);

	for(std::pair<std::string, TTF_Font*> font : cached_fonts){
		TTF_CloseFont(font.second);
	}
	std::filesystem::current_path(original_directory);
	return rasterized_glyphs;
}

//Seperates core glyphs by whitespace to create a vector of vectors of glyphs mainly used for layout purposes.
//
//This function is automatically called by refresh layout if the amount of cached words is not equal to the amount of words in the core_glyphs. 
//Automatic calling does not happen if core_glyphs are added without whitespace seperation.
void
glyphtext::refresh_words(std::unordered_map<glyph, rasterized_glyph, glyph_hash>& ras_info){
//TODO: Make sure every type of whitespace is handled
	glyphtext::word word;
	size_t previous;
	for(auto& g : this->glyphs){
		ascent = std::max(ascent, ras_info.at(g).ascent);
		descent = std::min(descent, ras_info.at(g).descent);

		auto& g_info = ras_info.at(g);

		switch(g.unicode){
		case ' ':
			default_space = std::max(default_space, g_info.advance);
			if(!word.glyphs.empty()){
				words.push_back(word);
				word.clear();
			}
			break;

		case '\n':
			word.glyphs.push_back(g);
			words.push_back(word);
			word.clear();
			break;

		default:
			word.glyphs.push_back(g);

			if(g_info.kerning.contains(previous)){
				word.length += g_info.kerning.at(previous);
			}
			
			word.length += g_info.advance;
		}

		previous = g.unicode;
	}
	if(!word.glyphs.empty()){
		words.push_back(word);
		word.clear();
	}
}

//Lays out glyphs with SDL_FRects's starting at their top-left corners.
//First point may not always be 0, 0
//Points are NOT given for whitespace(or atleast shouldnt be).
//
//Alignments are:
//GLYPHTEXT_ALIGN_CENTER
//GLYPHTEXT_ALIGN_LEFT
//GLYPHTEXT_ALIGN_RIGHT
//GLYPHTEXT_ALIGN_JUSTIFY
void
glyphtext::refresh_layout(std::unordered_map<glyph, rasterized_glyph, glyph_hash>& ras_info, int w, int alignment){
	layout.clear();

	int word_count = 0;
	bool previous_space = true;
	for(auto& glyph : glyphs){
		if(!isspace(glyph.unicode)){
			if(previous_space){
				word_count += 1;
				previous_space = false;
			}
		}else{
			previous_space = true;
		}
	}
	if(word_count != this->words.size()){
		refresh_words(ras_info);
	}

	std::vector<glyphtext::line> lines;
	glyphtext::line line;

	auto next_line = [&](){
		lines.push_back(line);
		line.clear();
	};

	for(auto& word : words){
		int spaces = line.words.size() - 1;
		if(alignment == GLYPHTEXT_ALIGN_JUSTIFY){
			if(spaces != -1 && (w - (line.length + word.length)) / (spaces + 1) < default_space){
				next_line();
			}
		}else if(line.length + (default_space * (spaces + 1)) + word.length > w){
			next_line();
		}

		if(word.length > w){
			glyphtext::word split_word;
			size_t previous;
			for(auto& glyph : word.glyphs){
				auto& g_info = ras_info.at(glyph);

				if(glyph.unicode == '\n'){
					line.words.push_back(split_word);
					line.length += split_word.length;
					split_word.clear();
					next_line();
					continue;
				}

				if(g_info.kerning.contains(previous)){
					line.length += g_info.kerning.at(previous);
				}

				if(split_word.length + g_info.advance > w){
					line.words.push_back(split_word);
					line.length += split_word.length;
					split_word.clear();
					next_line();
				}

				split_word.glyphs.push_back(glyph);
				split_word.length += g_info.advance;
				previous = glyph.unicode;
			}

			line.words.push_back(split_word);
			line.length += split_word.length;
			continue;
		}

		if(word.glyphs.back().unicode == '\n'){
			word.glyphs.pop_back();
			line.words.push_back(word);
			next_line();
		}else{
			line.words.push_back(word);
			line.length += word.length;
		}

	}
	if(!line.words.empty()){
		lines.push_back(line);
		line.clear();
	}
	
	int font_height = ascent - descent;
	int pen_y = font_height + descent;
	int pen_x = 0;
	double line_padding = 1.4;
	int lowest_point = 0;
	size_t previous = ' ';

	auto append_layout = [&](glyphtext::word& word){
		for(auto& glyph : word.glyphs){
			auto& rg = ras_info.at(glyph);
			
			if(rg.kerning.contains(previous)){
				debug("Glyph " << char(rg.unicode) << " kerning for " << char(previous) << " is " << rg.kerning.at(previous) << '\n');
				pen_x += rg.kerning.at(previous);
			}

			layout.push_back(
				SDL_FRect(pen_x + rg.min_x, 
				pen_y - rg.ascent, 
				rg.position_on_atlas.w, 
				rg.position_on_atlas.h)
			);

			lowest_point = std::max(lowest_point, pen_y - rg.descent);
			pen_x += rg.advance;
			previous = rg.unicode;
		}
		previous = ' ';
	};

	auto layout_line = [&](glyphtext::line& l, int& end_space){
		for(auto& word : l.words){
			append_layout(word);
			pen_x += end_space;
		}
	};

	for(int line_it = 0; line_it < lines.size(); ++line_it){
		auto& line = lines.at(line_it);
		int spaces = line.words.size() - 1;
		bool last_line = line_it == lines.size() - 1;

		if(alignment == GLYPHTEXT_ALIGN_LEFT){

			layout_line(line, default_space);

		}else if(alignment == GLYPHTEXT_ALIGN_RIGHT){

			pen_x = w - (line.length + (spaces * default_space));
			layout_line(line, default_space);

		}else if(alignment == GLYPHTEXT_ALIGN_CENTER){

			pen_x = (w - (line.length + (spaces * default_space))) / 2;
			layout_line(line, default_space);

		}else if(alignment == GLYPHTEXT_ALIGN_JUSTIFY){

			if(spaces == 0 || last_line){
				layout_line(line, default_space);
			}else{
				int spacing = (w - line.length) / spaces;
				layout_line(line, spacing);
			}
		}
		pen_y += font_height * line_padding;
		pen_x = 0;
	}

	this->height = lowest_point;
}

