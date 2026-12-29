/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   minimap.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cgasser <cgasser@student.42lausanne.ch>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 20:50:44 by cgasser           #+#    #+#             */
/*   Updated: 2026/12/22 20:54:32 by cgasser          ###   ####lausanne.ch   */
/*                                                                            */
/* ************************************************************************** */

#include "cgasser.h"

static int	get_minimap_color(t_data *data, int dx, int dy);
static void	draw_minimap_player(t_data *data);
static int	is_in_cone(t_cone *cone, int dx, int dy);
static int	blend_color(int bg, int fg, double alpha);
static void	draw_mm_pixel(t_data *data, t_cone *cone, int dx, int dy);

void	ft_draw_minimap(t_data *data)
{
	int	dx;
	int	dy;
	t_cone	cone;

	cone.dir_x = cos(data->player.angle);
	cone.dir_y = sin(data->player.angle);
	cone.cos_half_fov_sq = cos(FOV / 2);
	cone.cos_half_fov_sq *= cone.cos_half_fov_sq;
	dy = -MM_RADIUS;
	while (dy <= MM_RADIUS)
	{
		dx = -MM_RADIUS;
		while (dx <= MM_RADIUS)
		{
			if (dx * dx + dy * dy <= MM_RADIUS * MM_RADIUS)
				draw_mm_pixel(data, &cone, dx, dy);
			dx++;

		}
		dy++;
	}
	draw_minimap_player(data);
}

static int	get_minimap_color(t_data *data, int dx, int dy)
{
	int	x;
	int	y;
	char	*line;

	x = floor(data->player.x + dx / (double)MM_SCALE);
	y = floor(data->player.y + dy / (double)MM_SCALE);
	if (x < 0 || y < 0 || y > data->map.map_y_max)
		return (0x151515);
	line = data->map.map_save[y];
	if (x >= (int)ft_strlen(line) || line[x] == ' ')
		return (0x151515);
	if (line[x] == '1')
		return (0xFFFFFF);
	return (0x505050);
}

static void	draw_minimap_player(t_data *data)
{
	int	end_x;
	int	end_y;

	end_x = MM_CENTER_X
		+ (int)(cos(data->player.angle) * MM_DIRECTION_LENGTH);
	end_y = MM_CENTER_Y
		+ (int)(sin(data->player.angle) * MM_DIRECTION_LENGTH);
	ft_draw_line(&data->display.frame, MM_CENTER_X, MM_CENTER_Y,
		end_x, end_y, YELLOW);
	ft_draw_circle(&data->display, MM_CENTER_X, MM_CENTER_Y,
		MM_PLAYER_RADIUS);
}

static int	is_in_cone(t_cone *cone, int dx, int dy)
{
	double	dot;
	double	dist_sq;

	dot = dx * cone->dir_x + dy * cone->dir_y;
	if (dot <= 0)
		return (0);
	dist_sq = dx * dx + dy * dy;
	if (dot * dot >= dist_sq * cone->cos_half_fov_sq)
		return (1);
	return (0);
}

static int	blend_color(int bg, int fg, double alpha)
{
	int	r;
	int	g;
	int	b;

	r = ((bg >> 16) & 0xFF) * (1 - alpha)
		+ ((fg >> 16) & 0xFF) * alpha;
	g = ((bg >> 8) & 0xFF) * (1 - alpha)
		+ ((fg >> 8) & 0xFF) * alpha;
	b = (bg & 0xFF) * (1 - alpha)
		+ (fg & 0xFF) * alpha;
	return ((r << 16) | (g << 8) | b);
}

static void	draw_mm_pixel(t_data *data, t_cone *cone, int dx, int dy)
{
	int	color;

	color = get_minimap_color(data, dx, dy);
	if (is_in_cone(cone, dx, dy))
		color = blend_color(color, MM_CONE_COLOR, MM_CONE_ALPHA);
	ft_pixel_put(&data->display.frame,
		MM_CENTER_X + dx, MM_CENTER_Y + dy, color);
}
