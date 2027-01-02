/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   rendering_3d.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atrombel <atrombel@student.42lausanne.c    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 07:48:30 by atrombel          #+#    #+#             */
/*   Updated: 2026/12/28 07:48:30 by atrombel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "cgasser.h"
#include "atrombel.h"

unsigned int	ft_pixel_get_color(t_img *texture, int x, int y)
{
	if (x < 0 || x >= texture->wh || y < 0 || y >= texture->ht)
		return (0);
	return (*(unsigned int *)
		(texture->addr + x * (texture->bpp / 8) + y * texture->sl));
}

void	draw_floor_ceiling(t_data *data)
{
	int	x[2];
	int	y[2];

	if (data->render.start_y > 0)
	{
		x[0] = data->render.column_x;
		y[0] = 0;
		x[1] = data->render.column_x;
		y[1] = data->render.start_y - 1;
		ft_draw_line(&data->display.frame, x, y, data->id.ceiling_color);
	}
	if ((data->render.end_y < WIN_HEIGHT - 1))
	{
		x[0] = data->render.column_x;
		y[0] = data->render.end_y + 1;
		x[1] = data->render.column_x;
		y[1] = WIN_HEIGHT - 1;
		ft_draw_line(&data->display.frame, x, y, data->id.floor_color);
	}
}

//double	texture_scale; Vertical texture scaling factor
void	draw_wall_column(t_data	*data, t_img *texture, double texture_scale)
{
	int	y;
	int	texture_y;

	y = data->render.start_y;
	while (y <= data->render.end_y)
	{
		texture_y = (y - data->render.raw_start_y) * texture_scale;
		ft_pixel_put(&data->display.frame, data->render.column_x,
			y, ft_pixel_get_color(texture, data->ray.texture_x, texture_y));
		y++;
	}
}

void	wall_height_calculation(t_data	*data)
{
	data->render.ratio = 1 / data->render.corrected_dist ;
	data->render.wall_height = data->render.ratio * data->render.k;
	data->render.raw_start_y = (WIN_HEIGHT / 2)
		- (data->render.wall_height / 2);
	data->render.end_y = (WIN_HEIGHT / 2) + (data->render.wall_height / 2);
	data->render.start_y = ceil(data->render.raw_start_y);
	if (data->render.start_y < 0)
		data->render.start_y = 0;
	if (data->render.end_y >= WIN_HEIGHT)
		data->render.end_y = WIN_HEIGHT - 1;
}

// 	int	texture_y;  Vertical pixel index in the selected texture
void	rendering_3d(t_data	*data, t_img	*texture)
{
	double	texture_scale;

	data->render.corrected_dist = cos(data->ray.angle_rel)
		* data->render.dist_wall;
	wall_height_calculation(data);
	texture_scale = texture->ht / data->render.wall_height;
	draw_floor_ceiling(data);
	draw_wall_column(data, texture, texture_scale);
}
